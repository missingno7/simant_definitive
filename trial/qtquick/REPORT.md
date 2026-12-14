# Qt Quick 6.8.3 trial

MinGW 13.1 Release, software scene graph, offscreen QPA, no window shown. Both programs
use the same Screen and replay. QML lives in the executable. Explicit qt6_wrap_cpp
avoids an AUTOMOC libuv spawn failure in this sandbox. No changes to trial_common.

## Implementation and cost

Physical lines including blanks, counted with Get-Content by primary responsibility,
after adding heading. 1,155 total, excluding generated files and this report.

- Layout 398 — Main, Inspector and Statistics QML, including inline bindings.
- Drawing 131 — painting.hpp and painting.cpp except lines 40–82.
- Text 32 — Caption.qml and model.cpp lines 8–28.
- Input and focus 182 — ActionButton, Scroller, painting.cpp 40–82 and screen.cpp 118–160.
- Engine binding 148 — remaining model.cpp and model.hpp.
- Build 13 — CMakeLists.txt. Harness and presentation 251 — remaining screen.*, shots and bench.
- Last change measured by git diff --no-index --numstat against the pre-heading copy
  of model.cpp, +1 / −0. Added `field(Label::heading, optional(a.direction));` only.

Qt supplies layout negotiation, SplitView capture, Tab order, text shaping and ScrollView.
One customized Basic style supplies key focus rings, button states and delayed ToolTip.
HoverHandler allows a disabled target to explain itself. Pointer and key events go to the
window. Eight Tabs from food reach the cycling range button. After capture, shots tests
Enter/Space, reverse Tab, list access, scrolling where needed, Exchange and Unpin.
Q_PROPERTY lists expose the public session, with stable row delegates and can/apply.
A lost pin keeps its last snapshot and shows Death or the transition cause. Layouts wrap
text, reserve numeric columns and stack statistics below 656 logical pixels of panel width.
The target and image carry DPR. Both Segoe UI faces are registered from Windows.
Two QQuickPaintedItems draw the common RGBA world and the history plot. Axis numbers
are sample ordinals and values. The ten toggle buttons double as a legend.
Limitations include scrolling to compare data on narrow displays, a tooltip that covers
the Commands heading, and overlapping curves on one scale. The broad model notification
re-evaluates rows each step. Qt did not supply the graph, camera or offscreen event driver.

## Timing

Startup 146.048 ms in the final shots run, main entry through return of the first
1280×720 start image, including Qt, game setup and first scene teardown, excluding PNG
and process loading. QML disk cache disabled. No cold filesystem guarantee.
The GUI thread advances the game every fourth animated frame outside timing. Layout
includes model refresh, interpolation invalidation, pumping Qt events and polishing.
Paint includes RenderControl sync and render, including world work. Total also includes
copying the complete target into the software presentation image. Scene change and
render requests gate both drawing and copying. No GPU or desktop presentation measured.

600 frames per row. Times are median / p95 milliseconds, followed by bytes per frame.

| Case | Layout | Paint | Total | Bytes |
|---|---|---|---|---|
| 1080p animated | .01875 / .4478 | 1.1306 / 1.8167 | 1.4654 / 2.451 | 8294400 |
| 1080p idle | .0011 / .0014 | 0 / .0001 | .0011 / .0015 | 0 |
| 4K animated | .0343 / .5434 | 4.30665 / 5.36 | 5.7606 / 7.1531 | 33177600 |
| 4K idle | .0011 / .0011 | 0 / .0001 | .0011 / .0012 | 0 |

Neither idle case repainted. Idle paint timings reflect clock and branch cost.

## Windows runtime beyond the game

139 files, 47,985,274 bytes summed from source lengths. windeployqt --release --dry-run
--list mapping --qmldir trial/qtquick --no-opengl-sw --no-system-d3d-compiler
--no-system-dxc-compiler --no-translations --skip-plugin-types qmltooling --include-plugins qoffscreen
on shots.exe still listed the debugging plugins below. This is a conservative inventory,
untested on a clean host. Excludes OS fonts, assets, licence notices and source distribution.
Each stem below takes .dll unless specified. Braces expand alternatives.

- Qt6{Core,Gui,Network,OpenGL,Qml,QmlMeta,QmlModels,QmlWorkerScript,Quick,QuickControls2,QuickControls2Basic,QuickControls2BasicStyleImpl,QuickControls2Impl,QuickLayouts,QuickShapes,QuickTemplates2,Svg}
- libgcc_s_seh-1, libstdc++-6, libwinpthread-1, generic/qtuiotouchplugin, iconengines/qsvgicon, imageformats/q{gif,ico,jpeg,svg}, networkinformation/qnetworklistmanager, platforms/q{offscreen,windows}, tls/q{certonlybackend,opensslbackend,schannelbackend}
- qmltooling/qmldbg_{debugger,inspector,local,messages,native,nativedebugger,preview,profiler,quickprofiler,server,tcp}
- Under qml/ each of these directories includes qmldir and plugins.qmltypes. QML has just those two. The others also include the indicated plugin.
- QtQml/qmlplugin, QtQml/Models/modelsplugin, QtQml/WorkerScript/workerscriptplugin, QtQuick/qtquick2plugin, QtQuick/Templates/qtquicktemplates2plugin, QtQuick/Shapes/qmlshapesplugin, QtQuick/Layouts/qquicklayoutsplugin
- QtQuick/Controls/impl/qtquickcontrols2implplugin, QtQuick/Controls/Basic/qtquickcontrols2basicstyleplugin, QtQuick/Controls/Basic/impl/qtquickcontrols2basicstyleimplplugin
- QtQuick/Controls/Basic also ships these 64 .qml files, listed by stem.
  AbstractButton Action ActionGroup ApplicationWindow BusyIndicator Button ButtonGroup Calendar CalendarModel CheckBox CheckDelegate ComboBox Container Control DayOfWeekRow DelayButton Dial Dialog DialogButtonBox Drawer Frame GroupBox HorizontalHeaderView ItemDelegate Label Menu MenuBar MenuBarItem MenuItem MenuSeparator MonthGrid Page
  PageIndicator Pane Popup ProgressBar RadioButton RadioDelegate RangeSlider RoundButton ScrollBar ScrollIndicator ScrollView SelectionRectangle Slider SpinBox SplitView StackView SwipeDelegate SwipeView Switch SwitchDelegate TabBar TabButton TextArea TextField ToolBar ToolButton ToolSeparator ToolTip TreeViewDelegate Tumbler VerticalHeaderView WeekNumberColumn

## Distribution

For open or proprietary apps using replaceable Qt DLLs, [LGPLv3 §§3–4](https://choosealicense.com/licenses/lgpl-3.0/) allows separate app terms. Give prominent Qt notices, preserve copyrights including in displayed credits, include GPLv3 and LGPLv3 texts and provide complete corresponding Qt source including changes under the applicable terms.
Allow compatible library substitution, execution and reverse engineering for debugging changes. Provide installation information where required. Static linking needs a relinking strategy. Audit modules, third-party notices, runtime licences and store terms before shipping. See [Qt obligations](https://www.qt.io/development/open-source-lgpl-obligations).
