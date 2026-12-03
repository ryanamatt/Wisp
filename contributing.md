# Contributing to Wisp
 
Thanks for wanting to help out! PRs are welcome for anything: bug fixes, new features, cleanup, docs, whatever you've got.
 
## Read this first
 
Wisp is a personal shell built for my own system (Arch + Hyprland). I don't plan on supporting setups that aren't mine. That means I might say no to a PR just because it doesn't fit my system or my taste, even if the code is great. Nothing personal. If you want something different, forking is totally fine under the MIT License.
 
If you're planning something big, opening an issue first can save you from writing code I'm not going to merge.
 
## Issues
 
Use the issue templates, they say what I need:
 
* **Bug report**: something is broken or behaving wrong
* **Feature request**: an idea or improvement
* **Maintenance**: refactoring, cleanup, or technical debt
* **Documentation**: missing, wrong, outdated, or unclear docs
For bugs, pasting the output of `wisp log tail` helps a lot.
 
## Getting set up
 
Everything you need is in the [Development section of the README](README.md#development): build requirements, `just build`, `just run`, and how to point a binary at a working tree. If you're new to the codebase, [architecture.md](docs/architecture.md) explains how the pieces fit together.
 
## Making a change
 
* Fork, branch, and open your PR against `master`. It's the only branch.
* Keep PRs small and focused. One thing per PR is way easier to review than ten.
* Run `tools/format.sh` before you push.
* Fill out the PR template. The "How I tested it" part matters, see below.
There's no strict code style beyond the formatter. Just match the code around you.
 
### Testing
 
There are no automated tests. Testing is done by hand:
 
```Bash
just build        # make sure it compiles
just run          # run it and actually use the thing you changed
wisp log tail     # check nothing is quietly erroring
```
 
Config changes only apply on startup, so use `wisp reload` after editing `config.json`.
 
### Docs
 
If your change touches something documented, update the docs in the same PR:
 
* **New config option**: follow the steps in the [Configuration section of architecture.md](docs/architecture.md#configuration) and add it to [config.md](config.md). Only bump `schemaVersion` for breaking changes (renaming, moving, or removing a key). A new optional setting doesn't need one.
* **New backend module**: see [C++ Code in architecture.md](docs/architecture.md#c-code) for the `add_wisp_qml_module()` steps.
* **New or changed feature**: update [features.md](docs/features.md).
* **New or changed theme**: update [theming.md](docs/theming.md).
## AI-assisted contributions
 
AI-assisted code is fine. You don't need to disclose it, but there are some rules:
 
* A human has to review all of it. You are responsible for every line you submit, no matter who or what wrote it.
* The code has to be understandable. If you can't explain what your PR does, it's not ready.
* Obvious slop gets closed on the spot. Unreviewed, untested, drive-by generated PRs are a waste of everyone's time.
## License
 
By contributing, you agree that your contributions are licensed under the [MIT License](LICENSE), same as the rest of Wisp.
 
