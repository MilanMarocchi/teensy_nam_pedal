const assert = require("assert");
const fs = require("fs");
const path = require("path");
const vm = require("vm");

class Element {
  constructor(tagName, id = "", ownerDocument = null) {
    this.tagName = tagName.toUpperCase();
    this.id = id;
    this.ownerDocument = ownerDocument;
    this.children = [];
    this.attributes = {};
    this.listeners = {};
    this.dataset = {};
    this.className = "";
    this.textContent = "";
    this.value = "";
    this.disabled = false;
    this.parentNode = null;
    this._innerHTML = "";
    this.classList = {
      toggle: (name, force) => {
        const parts = new Set(this.className.split(/\s+/).filter(Boolean));
        const enabled = force === undefined ? !parts.has(name) : !!force;
        if (enabled) parts.add(name);
        else parts.delete(name);
        this.className = [...parts].join(" ");
      }
    };
  }

  appendChild(child) {
    child.parentNode = this;
    if (!child.ownerDocument) child.ownerDocument = this.ownerDocument;
    if (child.id && child.ownerDocument) child.ownerDocument.byId.set(child.id, child);
    this.children.push(child);
    return child;
  }

  addEventListener(name, fn) {
    this.listeners[name] = this.listeners[name] || [];
    this.listeners[name].push(fn);
  }

  dispatch(name) {
    for (const fn of this.listeners[name] || []) fn({ target: this });
  }

  set innerHTML(html) {
    this._innerHTML = html;
    this.children = [];
    if (this.className === "block") {
      const strong = new Element("strong", "", this.ownerDocument);
      const match = html.match(/<strong>(.*?)<\/strong>/);
      strong.textContent = match ? match[1] : "";
      this.appendChild(strong);
      for (const label of ["Up", "Dn", "X"]) {
        const button = new Element("button", "", this.ownerDocument);
        button.textContent = label;
        button.disabled = html.includes(`${label}</button>`) && html.slice(0, html.indexOf(`${label}</button>`)).includes("disabled");
        this.appendChild(button);
      }
    } else if (this.className === "control") {
      const strong = new Element("strong", "", this.ownerDocument);
      const strongMatch = html.match(/<strong id="([^"]+)">(.*?)<\/strong>/);
      if (strongMatch) {
        strong.id = strongMatch[1];
        strong.textContent = strongMatch[2];
      }
      this.appendChild(strong);

      const input = new Element("input", "", this.ownerDocument);
      const inputMatch = html.match(/<input id="([^"]+)"[^>]*value="([^"]+)"/);
      if (inputMatch) {
        input.id = inputMatch[1];
        input.value = inputMatch[2];
      }
      this.appendChild(input);
    }
  }

  get innerHTML() {
    return this._innerHTML;
  }

  querySelector(selector) {
    if (selector === "input") return this.children.find(child => child.tagName === "INPUT") || null;
    if (selector === "strong") return this.children.find(child => child.tagName === "STRONG") || null;
    return null;
  }

  querySelectorAll(selector) {
    if (selector === "button") return this.children.filter(child => child.tagName === "BUTTON");
    return [];
  }
}

class Document {
  constructor() {
    this.byId = new Map();
    this.presetButtons = ["clean", "crunch", "lead"].map(name => {
      const el = new Element("button", "", this);
      el.dataset.preset = name;
      return el;
    });
  }

  createElement(tagName) {
    return new Element(tagName, "", this);
  }

  getElementById(id) {
    if (!this.byId.has(id)) this.byId.set(id, new Element("div", id, this));
    return this.byId.get(id);
  }

  querySelectorAll(selector) {
    if (selector === "[data-preset]") return this.presetButtons;
    return [];
  }
}

function loadGui() {
  const html = fs.readFileSync(path.join(__dirname, "..", "gui", "index.html"), "utf8");
  const script = html.match(/<script>([\s\S]*)<\/script>/)[1];
  const document = new Document();
  for (const id of [
    "connect", "reload", "bypass", "testTone", "loadChain", "defaultChain", "ampChain", "addBlock",
    "chain", "controls", "log", "serialState", "modelState", "inputState", "outputState", "cpuState", "maxState"
  ]) {
    document.getElementById(id);
  }
  const context = {
    document,
    window: {},
    navigator: {},
    TextEncoder,
    TextDecoder,
    console,
    setTimeout,
    clearTimeout
  };
  vm.createContext(context);
  vm.runInContext(script, context, { filename: "gui/index.html" });
  return { document, api: context.window.__ampGuiTest };
}

function plain(value) {
  return JSON.parse(JSON.stringify(value));
}

async function run() {
  const { document, api } = loadGui();

  assert.deepStrictEqual(plain(api.chain), ["gate", "lowcut", "drive", "amp", "cab", "presence", "output"]);
  assert.strictEqual(api.chainCommand(), "CHAIN gate lowcut drive amp cab presence output");

  api.parseState("STATE drive=2.500 output=0.620 gate=-64.0 lowcut=105.0 presence=0.28 cab=0.45 driveRange=0.4:2.8 presenceRange=-0.5:0.7 outputRange=0.25:1.2 chain=lowcut,gate,drive,amp,cab,presence,output test=1 bypass=0 model=1 in=0.123 out=0.456 cpu=3.2 max=4.8 msg=ok");
  assert.strictEqual(document.getElementById("drive").value, "2.500");
  assert.strictEqual(document.getElementById("output").value, "0.620");
  assert.strictEqual(document.getElementById("inputState").textContent, "0.123");
  assert.strictEqual(document.getElementById("outputState").textContent, "0.456");
  assert.strictEqual(document.getElementById("modelState").textContent, "loaded");
  assert.strictEqual(document.getElementById("bypass").textContent, "Active");
  assert.deepStrictEqual(plain(api.chain), ["lowcut", "gate", "drive", "amp", "cab", "presence", "output"]);
  assert.deepStrictEqual(plain(api.ranges.drive), [0.4, 2.8]);

  const sent = [];
  api.setWriter({
    write(chunk) {
      sent.push(new TextDecoder().decode(chunk).trim());
      return Promise.resolve();
    }
  });
  await api.sendPatch();
  assert.strictEqual(sent[0], "CHAIN lowcut gate drive amp cab presence output");
  assert(sent.includes("RANGE drive 0.4 2.8"));
  assert(sent.includes("SET drive 2.5"));
  assert(sent.includes("SET output 0.62"));

  api.clearWriter();
  await api.send("GET");
  assert(document.getElementById("log").textContent.includes("serial offline: GET"));

  const addBlock = document.getElementById("addBlock");
  addBlock.value = "drive";
  addBlock.dispatch("change");
  assert.strictEqual(api.chain.length, 8);
  assert.strictEqual(addBlock.disabled, true);

  console.log("PASS gui_smoke_test");
}

run().catch(error => {
  console.error(error);
  process.exit(1);
});
