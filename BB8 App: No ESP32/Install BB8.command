#!/bin/bash
# macOS ships Bash 3.2. Native tools never run in the original app directory.
set -euo pipefail
unset CDPATH
SOURCE=$(cd -P -- "$(dirname -- "$0")" && pwd)
export PATH="$HOME/bb8-tools/node/bin:$PATH:/opt/homebrew/bin:/usr/local/bin:/Applications/Cursor.app/Contents/Resources/app/resources/helpers"
export EXPO_NO_TELEMETRY=1 EXPO_OFFLINE=1 COCOAPODS_DISABLE_STATS=true

help_text() {
  cat <<'HELP'
BB-8 Pocket Pilot — standalone phone install, built on this Mac

Double-click this file in Finder, or run ./Install\ BB8.command MODE:
  check    List what's ready or missing. No installation or downloads.
  ios      Prepare a Release workspace, then sign and run it in Xcode.
  android  Build and install on one USB-connected Android phone.
  apk      Build an Android APK without connecting a phone.
  verify   Generate both native projects and bundle JS; no phone SDK needed.

Use internet on the Mac for build dependencies. No Expo account, cloud build,
store submission or paid developer membership is used. Each build gets a new
folder; the original app and previous builds are left alone.
HELP
}

missing() { printf '  Missing: %s\n' "$*"; problems=$((problems + 1)); }
die() { printf '\nStopped: %s\n' "$*" >&2; exit 1; }
menu=0
if [[ $# -eq 0 ]]; then
  help_text
  [[ -t 0 ]] || exit 0
  menu=1
  trap 'rc=$?; printf "\nPress Return to close. "; IFS= read -r _ || :; exit "$rc"' EXIT
  printf '\n1) Check this Mac   2) iPhone   3) Android USB   4) APK only   5) Verify\nChoose a number: '
  IFS= read -r choice
  case "$choice" in 1) mode=check;; 2) mode=ios;; 3) mode=android;; 4) mode=apk;; 5) mode=verify;; *) die "No option selected.";; esac
elif [[ $# -eq 1 ]]; then
  mode=$1
else
  help_text; exit 2
fi
case "$mode" in check|ios|android|apk|verify) ;; -h|--help|help) help_text; exit 0;; *) help_text; exit 2;; esac

problems=0
printf '\nShared tools:\n'
if command -v node >/dev/null && node -e 'process.exit(Number(process.versions.node.split(".")[0]) >= 24 ? 0 : 1)'; then
  printf '  Node %s\n' "$(node -v)"
else
  missing 'Node 24 or newer. A portable Mac Node download from nodejs.org works: put its bin/ at ~/bb8-tools/node/bin/.'
fi
if [[ -n "${BB8_NPM_CLI:-}" ]]; then
  npm_cmd=(node "$BB8_NPM_CLI")
else
  npm_cmd=(npm)
fi
if npm_version=$("${npm_cmd[@]}" --version 2>/dev/null); then
  printf '  npm %s\n' "$npm_version"
else
  missing 'npm. The official Mac Node 24+ download from nodejs.org includes it. Extract the full Node folder to ~/bb8-tools/node/; no global installation needed. Or set BB8_NPM_CLI to the absolute path of an existing npm-cli.js.'
fi

if [[ $mode == check || $mode == ios ]]; then
  printf '\niPhone:\n'
  # A per-process override also works when xcode-select points to Command Line Tools.
  if [[ -z "${DEVELOPER_DIR:-}" && -d /Applications/Xcode.app/Contents/Developer ]]; then
    export DEVELOPER_DIR=/Applications/Xcode.app/Contents/Developer
  fi
  if sdk=$(/usr/bin/xcrun --sdk iphoneos --show-sdk-version 2>/dev/null) && /usr/bin/xcodebuild -version >/dev/null 2>&1; then
    printf '  Xcode with iPhoneOS SDK %s\n' "$sdk"
    /usr/bin/xcodebuild -checkFirstLaunchStatus >/dev/null 2>&1 || missing 'Open Xcode once to review its terms and finish setup yourself.'
  else
    missing 'Full current Xcode with iOS support (free in the Mac App Store). Command Line Tools alone cannot install on an iPhone.'
  fi
  if pod_version=$(pod --version 2>/dev/null); then printf '  CocoaPods %s\n' "$pod_version"
  else missing 'CocoaPods (pod on PATH). See guides.cocoapods.org/using/getting-started.html.'; fi
fi

if [[ $mode == check || $mode == apk || $mode == android ]]; then
  printf '\nAndroid:\n'
  studio_jdk='/Applications/Android Studio.app/Contents/jbr/Contents/Home'
  found_java=0
  for jdk in "${JAVA_HOME:-}" "$studio_jdk" "$(/usr/libexec/java_home 2>/dev/null || :)"; do
    [[ -x "$jdk/bin/javac" ]] || continue
    if version=$("$jdk/bin/javac" -version 2>&1) && [[ "$version" =~ javac[[:space:]]+([0-9]+) ]] && (( BASH_REMATCH[1] >= 17 )); then
      export JAVA_HOME="$jdk"; export PATH="$jdk/bin:$PATH"; found_java=1; printf '  %s\n' "$version"; break
    fi
  done
  [[ $found_java == 1 ]] || missing 'JDK 17+ (the JDK bundled with Android Studio works); set JAVA_HOME if installed elsewhere.'
  sdk_root=${ANDROID_HOME:-${ANDROID_SDK_ROOT:-"$HOME/Library/Android/sdk"}}
  export ANDROID_HOME="$sdk_root" ANDROID_SDK_ROOT="$sdk_root"
  adb="$sdk_root/platform-tools/adb"
  # Versions from SDK 58 / RN 0.88's version catalog. No sdkmanager or license commands.
  if [[ ! -d "$sdk_root" ]]; then
    missing "Android SDK at $sdk_root (set ANDROID_HOME if elsewhere). In Android Studio → SDK Manager install Platform 37, Build-Tools 37.0.0, Platform-Tools, NDK (Side by side) 27.1.12297006 and CMake 3.22.1."
  else
    [[ -f "$sdk_root/platforms/android-37/android.jar" ]] || missing 'SDK Manager → SDK Platforms → Android API 37.'
    [[ -x "$sdk_root/build-tools/37.0.0/aapt2" ]] || missing 'SDK Tools → Show Package Details → Android SDK Build-Tools 37.0.0.'
    [[ -f "$sdk_root/ndk/27.1.12297006/source.properties" ]] || missing 'SDK Tools → Show Package Details → NDK (Side by side) 27.1.12297006.'
    cmake_version=''
    for cm in "$sdk_root/cmake/3.22.1" "$sdk_root"/cmake/3.*; do
      [[ -x "$cm/bin/cmake" && -x "$cm/bin/ninja" ]] || continue
      cmake_version=${cm##*/}; break
    done
    [[ -n "$cmake_version" ]] || missing 'SDK Tools → Show Package Details → CMake 3.22.1.'
    [[ -x "$adb" || $mode == apk ]] || missing 'SDK Tools → Android SDK Platform-Tools (adb).'
    printf '  SDK location: %s\n' "$sdk_root"
  fi
fi
if (( problems )); then die 'Get the listed tools for your platform, then rerun that option. No build was started.'; fi
if [[ $mode == check ]]; then printf '\nBuild tools found. Choose iPhone or Android to install.\n'; exit 0; fi

abis='arm64-v8a,x86_64'  # The bundled llama engine supports 64-bit Android.
if [[ $mode == android ]]; then
  [[ "$("$adb" -d get-state 2>/dev/null || :)" == device ]] ||
    die 'Connect one unlocked Android phone by USB, enable Developer options → USB debugging, and allow this Mac. Or use "apk" without a phone.'
  abi_list=$("$adb" -d shell getprop ro.product.cpu.abilist | tr -d '\r')
  case ",$abi_list," in *,arm64-v8a,*) abis=arm64-v8a;; *,x86_64,*) abis=x86_64;; *) die 'The on-device AI library needs a 64-bit Android phone.';; esac
  device_api=$("$adb" -d shell getprop ro.build.version.sdk | tr -d '\r')
  [[ "$device_api" =~ ^[0-9]+$ && "$device_api" -ge 24 ]] || die 'This build needs Android 7.0 (API 24) or newer.'
fi

# mktemp allocates a private NEW directory. Spaces/colons in the source path
# are harmless; the native toolchain only sees this path and real file copies.
parent=$(cd -P -- "$HOME" && pwd)
if [[ $mode == verify || "$parent" =~ [^/a-zA-Z0-9._-] || "$parent/" == "$SOURCE/"* ]]; then parent=/private/tmp; fi
stage=$(mktemp -d "$parent/BB8-Pocket-Pilot.XXXXXXXX")
printf '\nBuild folder (kept even on failure):\n  %s\n' "$stage"
mkdir "$stage/app"
cd "$stage/app"
# Only Expo input files, not unrelated notes, native output, credentials or caches.
for name in package.json package-lock.json app.json; do
  [[ -f "$SOURCE/$name" && ! -L "$SOURCE/$name" ]] || die "Expected $name next to this launcher."
  cp "$SOURCE/$name" .
done
for f in "$SOURCE"/*.js "$SOURCE"/*.jsx "$SOURCE"/*.ts "$SOURCE"/*.tsx "$SOURCE"/*.cjs "$SOURCE"/*.mjs; do
  [[ -f "$f" && ! -L "$f" ]] || continue
  cp "$f" .
done
for dir in assets src; do
  [[ -d "$SOURCE/$dir" && ! -L "$SOURCE/$dir" ]] || continue
  # No symlink following; build tools must not write through to the source.
  /usr/bin/rsync -rt --exclude='.*' "$SOURCE/$dir" .
done
export npm_config_audit=false npm_config_fund=false
printf '\nGetting locked dependencies in the new folder…\n'
"${npm_cmd[@]}" ci --ignore-scripts --no-audit --no-fund
if [[ $mode != verify ]]; then
  # Only install hook in this lockfile. It checks SHA-256 for the native AI
  # libraries; a JS-only install can otherwise look successful without them.
  RNLLAMA_SKIP_POSTINSTALL=0 node node_modules/llama.rn/install/download-native-artifacts.js ||
    die 'Could not download/verify the llama.rn native libraries. Check Mac internet access to GitHub Releases and retry.'
  node -e 'const fs=require("node:fs"),root="node_modules/llama.rn/"; for(const a of require("./"+root+"install/native-artifacts.json").artifacts){if(!fs.existsSync(root+a.relativePath)||fs.readFileSync(root+a.markerPath,"utf8").trim()!==a.sha256)throw Error("Missing native library: "+a.name)}'
fi
platform=$mode
case "$mode" in apk) platform=android;; verify) platform=all;; esac
node node_modules/expo/bin/cli prebuild --platform "$platform" --no-install --template ./node_modules/expo/template.tgz
if [[ $platform == ios || $platform == all ]]; then
  # Set only the generated copy's Run action to Release: a Debug build
  # expects Metro, which the phone cannot reach on the robot's Wi-Fi.
  scheme=(ios/*.xcodeproj/xcshareddata/xcschemes/*.xcscheme)
  [[ ${#scheme[@]} -eq 1 && -f "${scheme[0]}" ]] || die 'Expected one generated iPhone app scheme.'
  node -e 'const fs=require("node:fs"),p=process.argv[1],s=fs.readFileSync(p,"utf8"),re=/(<LaunchAction\s[^>]*?\bbuildConfiguration\s*=\s*")[^"]+"/; if(!re.test(s))throw Error("No Run configuration");fs.writeFileSync(p,s.replace(re,(_,start)=>start+"Release\""))' "${scheme[0]}"
  # GUI Xcode does not get the same PATH as Terminal. Use a short path to
  # the selected Node executable in build phases, including CocoaPods phases.
  mkdir "$stage/bin"; ln -s "$(node -p 'process.execPath')" "$stage/bin/node"
  printf 'export NODE_BINARY="%s/bin/node"\nexport PATH="%s/bin:$PATH"\nexport EXPO_NO_TELEMETRY=1 EXPO_OFFLINE=1\n' "$stage" "$stage" > ios/.xcode.env.local
fi

case "$mode" in
  verify)
    node node_modules/expo/bin/cli export --platform all --max-workers 2 --output-dir "$stage/bundles"
    printf '\nBoth native projects and production JS bundles are in %s.\nThis check does not compile native code, download the AI libraries or install an app.\n' "$stage"
    ;;
  ios)
    (cd ios && pod install)
    workspace=(ios/*.xcworkspace)
    [[ ${#workspace[@]} -eq 1 && -d "${workspace[0]}" ]] || die 'CocoaPods did not create an app workspace.'
    printf '\nPrepared Release workspace: %s/%s\n' "$PWD" "${workspace[0]}"
    cat <<'IOS'
1. Connect the unlocked iPhone (iOS 16.4+), trust this Mac and enable
   Settings → Privacy & Security → Developer Mode if asked.
2. In Xcode → Settings → Accounts, sign in with your free Apple Account.
3. Click the blue BB8PocketPilot project → app target → Signing & Capabilities.
   Enable automatic signing and choose your Personal Team. If the identifier
   is taken, change it in this generated workspace to a unique one.
4. Choose your iPhone at the top and click ▶ Run. Wait for the app to open.
   Trust the developer in iPhone Settings if prompted. On normal internet
   Wi-Fi, download the offline AI in Chat. Then unplug USB, join BB8-Drive
   and allow Local Network. Launch the app from the Home Screen.
Free Personal Team installs normally expire after 7 days; run again from
this same workspace to renew. No App Store upload is needed.
IOS
    /usr/bin/open -a Xcode "${workspace[0]}"
    ;;
  android|apk)
    (cd android && ./gradlew --no-scan --console=plain \
      -Pandroid.builder.sdkDownload=false -Porg.gradle.java.installations.auto-download=false \
      "-Pandroid.cmakeVersion=$cmake_version" "-PreactNativeArchitectures=$abis" :app:assembleRelease)
    apk="$PWD/android/app/build/outputs/apk/release/app-release.apk"
    [[ -s "$apk" ]] || die 'Gradle did not produce the release APK.'
    printf '\nStandalone APK for personal sideloading (template test key, not Play Store signing):\n  %s\n' "$apk"
    if [[ $mode == android ]]; then
      "$adb" -d install -r "$apk" || die 'Phone install failed; the APK is kept above. No app was uninstalled. Check the phone for a USB/install prompt.'
      printf 'Installed. Disconnect USB and open BB-8 Pocket Pilot. On internet Wi-Fi, download the offline AI in Chat. Then join BB8-Drive.\n'
    else
      printf 'Copy the APK to your 64-bit Android phone, tap it in Files and allow installation from Files if asked.\n'
      if [[ $menu == 1 ]]; then /usr/bin/open -R "$apk"; fi
    fi
    ;;
esac
