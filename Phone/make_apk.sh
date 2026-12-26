#!/bin/bash
# Builds TinyTree.apk. Then: adb install -r TinyTree.apk
set -e; cd "$(dirname "$0")"; python build.py
SDK="$LOCALAPPDATA/Android/Sdk"; BT="$SDK/build-tools/35.0.1"; JAR="$SDK/platforms/android-35/android.jar"; export JAVA_HOME="$LOCALAPPDATA/Programs/jdk-17"; export PATH="$JAVA_HOME/bin:$PATH"
O=android/out; rm -rf $O; mkdir -p $O/assets $O/cls; cp TinyTree.html $O/assets/index.html
"$BT/aapt2" compile --dir android/res -o $O/res.zip
"$BT/aapt2" link -o $O/a.apk -I "$JAR" --manifest android/AndroidManifest.xml -A $O/assets $O/res.zip $DEBUG
javac -nowarn --release 11 -cp "$JAR" -d $O/cls android/src/tiny/tree/Main.java 2>&1 | grep -v "^Note" || true
java -cp "$BT/lib/d8.jar" com.android.tools.r8.D8 --release --min-api 26 --lib "$JAR" --output $O $(find $O/cls -name '*.class')
(cd $O && python -c "import zipfile; zipfile.ZipFile('a.apk','a',zipfile.ZIP_DEFLATED).write('classes.dex')")
"$BT/zipalign" -f 4 $O/a.apk $O/b.apk
java -jar "$BT/lib/apksigner.jar" sign --ks "$APPDATA/Godot/keystores/debug.keystore" --ks-pass pass:android --key-pass pass:android --out "${1:-TinyTree.apk}" $O/b.apk; rm -f "${1:-TinyTree.apk}.idsig"
ls -la "${1:-TinyTree.apk}"
