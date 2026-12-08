# Release method

- change set(RUQOLA_STABLE_VERSION false) in toplevel CMakeLists.txt to true
- change set(RUQOLA_RELEASE_VERSION "yy.MM.dd") in toplevel CMakeLists.txt
  (used by TextAddonsWidgets::NeedUpdateVersionUtils in
  src/widgets/ruqolamainwidget.cpp to show when version is too old)
- CI builds: [https://cdn.kde.org/ci-builds/network/ruqola/](https://cdn.kde.org/ci-builds/network/ruqola/)

## Update generate binaire

- sysadmin/repo-metadata (update version here)
- sysadmin/ci-utilities (update version here)
