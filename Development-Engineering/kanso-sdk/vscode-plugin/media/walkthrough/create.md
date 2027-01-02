# One folder per application

`<Category>/<app>/` holds everything: the README, the licence, the build file and the source, or a recipe that names it.

- **Native application**: C++ with the Kanso kits. You get a window with a menu, a button and a layout that follows the UI standards.
- **Port**: a recipe with the source address and its SHA-256, and the build steps. Add the project's licence text yourself.

The folder is checked against the App policy each time you save. What it finds is in the Problems view.
