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

Choose a project license before making the repository public. The firmware depends on third-party projects with their own licenses, including BALibrary and TONE3000 `nam-pedal`; check those licenses before deciding how to publish derived firmware.

Until a license file is added, GitHub will treat this repository as all rights reserved by default.
