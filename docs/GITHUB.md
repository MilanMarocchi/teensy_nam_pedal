# GitHub Publishing Notes

## Before Pushing

Check the repo state:

```sh
git status
git submodule status --recursive
```

Push the main repo normally:

```sh
git remote add origin <your-github-repo-url>
git push -u origin main
```

The vendor code is tracked as submodules, not copied into this repository:

- `external/BALibrary`
- `external/nam-pedal`

Anyone cloning should use:

```sh
git clone --recurse-submodules <your-github-repo-url>
```

or, after a normal clone:

```sh
git submodule update --init --recursive
```

## Ignored Model Files

Full `.nam` and `.namb` model containers are ignored by `.gitignore`:

```text
models/*.nam
models/*.namb
```

The repo does include the small derived `.a2n` files used by the firmware:

```text
models/fender_deluxe_klon.a2n
models/rectifier_red_ts9.a2n
```

## License

This repository uses GPL-3.0-or-later for the combined firmware source. Keep the root `LICENSE` file and `THIRD_PARTY_LICENSES.md` when publishing.

Third-party projects keep their own licenses:

- `external/BALibrary`
- `external/nam-pedal`
- `external/nam-pedal/NeuralAmpModelerCore`
- `external/nam-pedal/nam-binary-loader`

BALibrary's root license file in this checkout is LGPL-2.1, while many BALibrary source headers contain GPL v3-or-later notices. This is why the combined firmware is published under GPL-3.0-or-later rather than MIT.

Model captures and generated model-weight assets may have separate source terms. Do not assume every `.nam`, `.namb`, or generated weight file can be redistributed just because this repository's source code is available.
