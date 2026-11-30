# Diagnostic export checks

The host checks compile the production file helpers directly with a regular JDK, without Android stubs. From the repository root:

```sh
javac -encoding UTF-8 -d out/diagnostic-test vita3k/game-frontend/android/src/main/java/io/github/vitarecomps/frontend/DiagnosticLog.java vita3k/game-frontend/android/src/main/java/io/github/vitarecomps/frontend/DiagnosticStore.java vita3k/game-frontend/android/tests/DiagnosticLogTest.java vita3k/game-frontend/android/tests/DiagnosticStoreTest.java
java -ea -cp out/diagnostic-test io.github.vitarecomps.frontend.DiagnosticLogTest
java -ea -cp out/diagnostic-test io.github.vitarecomps.frontend.DiagnosticStoreTest
```

The tests cover bounded tail reads, key-line redaction including CRLF, unchanged inputs, cutoffs after a newline and inside a UTF-8 line, invalid limits, unique immutable A/B snapshots, full UTF-8 content longer than the old preview limit, exact filename resolution, rejected paths and missing files, and default/reordered/single-column provider projections. Unsupported projection columns are omitted. Matching key-line filtering is not a general secret sanitizer.

Each user-requested report is written once to a unique file in app-private `files/diagnostic-reports`. Its content URI identifies that exact file; later reports do not replace it. Reports are retained until app data is cleared or the app is uninstalled, so an attachment is not silently deleted while a recipient may still need it. Only explicit URI read grants expose individual reports. The provider rejects writes and never falls back to a different report.

Collection and report writing run on a dedicated worker. The complete collected text is passed to the preview; its Share button uses that same snapshot file without collecting again or reading files on the UI thread. Native launch failure notes are written on SDL's worker before its short-lived process exits; a main-thread caller queues note writing instead.

## Android device checks

Compile the frontend against Android SDK 35 and the pinned SDL Android sources as in the normal build. On an Android device:

1. From setup, preview report A, then use its Share button to send/save the attachment through another app. Verify the complete preview, including its end, matches the saved UTF-8 text.
2. Keep A's URI in a test client (or keep the receiving app's attachment pending). Generate/view report B. Read A again through its original granted URI: A's bytes, name and size must be unchanged; B must have a different name/URI.
3. Query an exported report URI with null projection, size only, name only, and size then name. Verify returned supported columns and values follow the requested order. Reject write access, invented filenames, traversal paths and missing reports.
4. After a failed setup step, export from setup again and verify the relevant setup log or native-launch error is present. Also check the in-game Debug action where setup has succeeded.
5. Leave/rotate/recreate the activity during report preparation and confirm there is no stale dialog or crash. Report preparation must leave the UI responsive.

## Touch layout host checks

Use JDK 17 or later and the [org.json 20240303 JAR](https://maven-central.storage-download.googleapis.com/maven2/org/json/json/20240303/json-20240303.jar). From the Vita3K repository root in Bash, with the JAR saved in `out/`:

```sh
android=vita3k/game-frontend/android
src=$android/src/main/java/io/github/vitarecomps/frontend
json=out/json-20240303.jar
classes=out/touch-layout-test
javac --release 17 -encoding UTF-8 -cp "$json" -d "$classes" \
    "$src"/{AnalogActivation,AnalogControl,ButtonAppearance,ControlElement,ControlLayout,DPadControl,EditorGeometry,FloatingAnalog,InputStateAggregator,StickInput,TouchInputManager,TouchTargetMap,TouchLayoutStore}.java \
    "$android"/tests/{ControlsCostRegression,TouchLayoutTest}.java
java -cp "$classes:$json" io.github.vitarecomps.frontend.ControlsCostRegression
java -cp "$classes:$json" io.github.vitarecomps.frontend.TouchLayoutTest
```

On Windows, use `;` between entries on the Java classpath. The checks cover 22,500 stick response samples, idle scheduling, target coordinates at three aspect ratios, activation bounds, simultaneous input sources, touch cancellation, tool placement and layout persistence.

## Driver package host checks

`DriverPackageTest` compiles `DriverPackage` directly with a regular JDK, without Android stubs. From the Vita3K repository root:

```sh
javac --release 17 -encoding UTF-8 -d out/driver-test vita3k/game-frontend/android/src/main/java/io/github/vitarecomps/frontend/DriverPackage.java vita3k/game-frontend/android/tests/DriverPackageTest.java
java -ea -cp out/driver-test io.github.vitarecomps.frontend.DriverPackageTest
```

It checks entry path safety, ELF64/little-endian/`ET_DYN`/`EM_AARCH64` validation, `meta.json` and `driver_name.txt` resolution, single-library normalization, cumulative uncompressed size / compressed size / entry-count limits, duplicate-entry rejection, and atomic placement without leftover `.part` or cache files.
