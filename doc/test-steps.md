# UI test steps

A Glacier app can run a scripted UI test: a plain text file of steps that click, type, check values and save
screenshots. libglacierapp runs the steps inside the app, so the test sees the real app with its real QML, models and
theme. Use the steps for:

- a regression test of the user interface in `ctest` and in the CI,
- screenshots of every page, for example before and after a change in a pull request.

The steps need libglacierapp 1.2.11 or newer. `hold` and `drag` came in 1.2.12. `click` and `__steps.item()` find
an item by its id since 1.2.13; older versions find only the `objectName`.

## Run the steps

`GlacierApp::showWindow()` starts the steps when the variable `GLACIER_TEST_STEPS` names a steps file:

```bash
QT_QPA_PLATFORM=offscreen GLACIER_TEST_STEPS=tests/steps/glacier-filemuncher.steps GLACIER_TEST_DIR=shots \
    glacier-filemuncher
```

- `GLACIER_TEST_STEPS`: the steps file.
- `GLACIER_TEST_DIR`: the folder for the screenshots; it is created when needed. Default: the current folder.
- `QT_QPA_PLATFORM=offscreen`: no screen is needed. Leave it out to watch the steps run in a window.

The app prints each step. After the last step the app quits with exit code 0. At the first failed step it prints the
reason and quits with exit code 1:

```
test steps: tests/steps/example.steps, screenshots in shots
step 1: waitfor rows.count === 4
step 2: click cancelButton
  FAILED: timeout after 5000 ms: no visible item with the id or objectName cancelButton
test steps: FAIL
```

The step number is the line number in the file. The exit code reaches the shell only when `main()` returns the value
of `exec()`: `return app->exec();`.

## The steps file

One step per line. Empty lines and lines that start with `#` are ignored. The first word is the step, the rest of
the line is its argument.

| Step | What it does |
| --- | --- |
| `wait MS` | Waits MS milliseconds. |
| `waitfor EXPR [TIMEOUT_MS]` | Waits until the expression is true. Fails after the timeout (default 5000 ms). |
| `expect EXPR` | Fails when the expression is false and prints its value. |
| `js EXPR` | Evaluates the expression, for example to call a function or to set a property. |
| `click NAME` | Waits up to 5000 ms until an item with this id or `objectName` is visible, then clicks its center. |
| `tap X Y` | Clicks at window coordinates. |
| `hold X Y [MS]` | Presses at window coordinates and releases after MS milliseconds (default 1500): press and hold. |
| `drag X1 Y1 X2 Y2` | Presses at X1 Y1, moves to X2 Y2 in ten steps, releases: a swipe or a slow scroll. |
| `type TEXT` | Sends the key presses of TEXT to the item with the active focus. |
| `key NAME` | Sends one key: `Return`, `Backspace`, `Escape`, `Left`, `Right`, `Up` or `Down`. |
| `shot NAME` | Saves the window to `GLACIER_TEST_DIR/NAME.png`. |

Examples:

```
wait 500
waitfor rows.count === 4 2000
expect root.opened === "Carol"
js __window.width = 720
click okButton
tap 250 30
hold 60 160
hold 60 160 800
drag 170 160 250 160
type Hello world
key Return
shot 01-main
```

A number at the end of `waitfor` is the timeout, unless an operator stands before it: in
`waitfor rows.count === 4` the 4 is part of the expression, and the timeout is 5000 ms.

`type` and `key` fail when no item has the active focus. Click a text field first to give it the focus.

## Expressions

`waitfor`, `expect` and `js` take a QML expression. It is evaluated in the context of the root object of the app, the
window: the ids of the main QML file and the properties of the window are visible, for example `pageStack`, or a model
that the app sets as a context property. Two more names are there:

- `__window`: the window. Set its size in the first steps, so that coordinates and screenshots are the same in every
  run: `js __window.width = 720`.
- `__steps.item(NAME)`: the first visible item with this id or `objectName`, as `click` finds it, or `null`. Use it
  for items of other QML files, whose ids the expressions cannot see:

  ```
  expect __steps.item("rowLabel").text === "Alice"
  expect __steps.item("no such item") === null
  ```

An expression can be any JavaScript expression, for example
`pageStack.currentItem.children[0].children.some(c => c.visible && c.headingText === "Open file")`.
A step is always one line.

## How items are found

`click NAME` and `__steps.item(NAME)` search the items of the window in tree order and take the first one that:

- has the id NAME in the QML file where it is created, or the `objectName` NAME,
- is visible, with all its parents, and has a width and a height above 0.

The id works also inside other QML files and delegates, where the expressions cannot see it. The root item of a QML
file is found by the id given where it is used: with `Panel { id: myPanel }` in the main file, `click myPanel`
works, but the id inside `Panel.qml` does not.

You don't need an `objectName` for most items: an id that the QML code has anyway is enough.

In a list, every row has the same id, so `click row` takes the first visible row. To reach another row:

- Use the view in an expression: `expect rows.itemAtIndex(2).children[0].text === "Carol"`.
- Give the delegate an `objectName` made from the model data, when a step must click a given row:

  ```qml
  delegate: Rectangle {
      id: row
      objectName: "row " + modelData
      ...
  }
  ```

  ```
  click row Carol
  ```

  The name may contain spaces: `click` takes the rest of the line.
- Tap its window coordinates with `tap`.

`click` clicks the center of the item. It does not scroll the item into view and does not check that another item
covers it.

## Screenshots

`shot NAME` saves the window, not the screen, as `GLACIER_TEST_DIR/NAME.png`. Start the names with a number, so that
the files sort in the order of the steps: `shot 01-main`, `shot 02-settings`. Wait for animations before a shot,
for example `waitfor pageStack.depth === 2 && !pageStack.busy` and then a short `wait`.

The screenshots show the real theme only when the theme and its font are installed (`nemo-theme-glacier`,
`google-opensans-fonts`).

## Add a ctest

Keep the steps in `tests/steps/APP.steps` and add a test named `ui_steps` in `tests/CMakeLists.txt`:

```cmake
find_package(Glacier 1.2.13 COMPONENTS App REQUIRED)

set(UI_STEPS_HOME ${CMAKE_CURRENT_BINARY_DIR}/ui-steps-home)
add_test(NAME ui_steps COMMAND glacier-example)
set_tests_properties(ui_steps PROPERTIES
    TIMEOUT 300
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;\
GLACIER_TEST_STEPS=${CMAKE_CURRENT_SOURCE_DIR}/steps/glacier-example.steps;\
GLACIER_TEST_DIR=${CMAKE_BINARY_DIR}/screenshots;\
HOME=${UI_STEPS_HOME};XDG_CONFIG_HOME=${UI_STEPS_HOME}/.config;\
XDG_DATA_HOME=${UI_STEPS_HOME}/.local/share;XDG_CACHE_HOME=${UI_STEPS_HOME}/.cache")
```

Then run `ctest --test-dir build --output-on-failure`. Examples with more setup are in the `tests/` folders of
glacier-browser (a home folder with web pages), glacier-filemuncher (a home folder with files), glacier-gallery (a
private session bus with an indexer) and glacier-messages (a fixture that prepares the address book).

When the app loads its own QML module from the install path, copy the module into the build folder and set
`ENVIRONMENT_MODIFICATION "QML_IMPORT_PATH=path_list_prepend:${CMAKE_CURRENT_BINARY_DIR}/qml"`, as glacier-gallery
does.

## Run it in the CI

The shared workflow `nemomobile-ux/.github/.github/workflows/build-test.yml` installs the build dependencies of the
package from devel:NemoMobile in openSUSE Tumbleweed, runs the commands and uploads `build/screenshots/*.png` as the
artifact `screenshots-plain`. So keep the build folder `build` and `GLACIER_TEST_DIR` in `build/screenshots`.
`.github/workflows/tests.yml`:

```yaml
name: Tests

on:
  pull_request:
  push:
    branches: [master]

jobs:
  tests:
    uses: nemomobile-ux/.github/.github/workflows/build-test.yml@v2
    with:
      package: glacier-example
      # The UI steps need the QML modules, the font and the icons of the theme
      extra-packages: >-
        qt6-declarative-imports qtquickcontrols-nemo google-opensans-fonts nemo-theme-glacier
      plain: |
        cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTS=ON
        cmake --build build
        ctest --test-dir build --output-on-failure
```

Add the packages of the QML modules that the app imports, for example `qt6qmlimport(Nemo.DBus)`.

## Tips

- Run the app with its own home folder (`HOME` and the `XDG_*` folders), filled by a script before the test. Then the
  data of the developer stays untouched, and every run starts from the same state. The window size is saved in the
  settings too.
- Wait for a condition with `waitfor` instead of a long `wait`: it goes on as soon as the condition is true and says
  what was wrong when it fails. Use `wait` only before a `shot`, for animations.
- Set the window size in the first steps. Coordinates of `tap` depend on it. Test portrait and landscape.
- Use `click` with an id rather than `tap` with coordinates: it still works when the layout changes.
- `js` can open a page directly, which is shorter than clicking through the app:
  `js pageStack.push(Qt.resolvedUrl("pages/About.qml"))`.
- An app that talks to services over D-Bus can run on a private bus: `dbus-run-session -- glacier-example`.
- Add `QT_FORCE_STDERR_LOGGING=1` to see the log of the app in the output of `ctest`.
- Write in a comment at the top of the steps file what the steps cover and what they don't.

## Limits

- One mouse pointer only: no multi-touch, so no pinch. The steps send mouse events, not touch events.
- `drag` moves slowly, so a view scrolls by the distance of the drag but does not flick.
- `key` knows only the seven keys above. No modifiers such as Shift or Ctrl.
- The steps see one window, the one of `GlacierApp::showWindow()`. Other windows, and the system UI, are out of reach.
- No conditions or loops in the steps file. An expression can hold some logic.
- The app quits after the last step, so a steps file is one complete test.
