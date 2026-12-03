# Building androidprocmon from source

Packages and releases are listed in the [README](../README.md#installation). To build it yourself:

## Windows
Suppose you have installed and configured:
* git
* QT + MinGW (not sure that with MSVC it will works)

Perform next steps:
 1. Download sources to your project dir:
 
 `
 git clone https://github.com/coozoo/androidprocmon
 `

 2. Open QtCreator
And open androidprocmon.pro
 3. Compile
 
  Optionally if you want to run it outside qtcreator:
  
 4. place generated exe file to separate directory and run from command line (or perform manual copy of ddls):
   
   `windeployqt androidprocmon.exe`

**Windows build under Wine** (for trying the Windows build on Linux; Windows itself needs none of
this). Qt reads each screen's color profile with `WcsCreateIccProfile`, which Wine does not have:
at start Wine prints "unimplemented function mscms.dll.WcsCreateIccProfile", Qt is left without a
screen, and the program crashes a moment later (a page fault reading address 8). Either:

* move the profile away, Qt then takes sRGB, the same to the eye:

  ```bash
  mv ~/.wine/drive_c/windows/system32/spool/drivers/color/"srgb color space profile.icm" ~/
  ```

* or use Windows' own `mscms.dll`, out of the Windows 7 SP1 update (winetricks keeps it in its
  cache once a verb has needed it; else download it from Microsoft, about 900 MB):

  ```bash
  SP1=~/.cache/winetricks/win7sp1/windows6.1-KB976932-X64.exe
  [ -f "$SP1" ] || { mkdir -p "$(dirname "$SP1")" && wget -O "$SP1" http://download.windowsupdate.com/msdownload/update/software/svpk/2011/02/windows6.1-kb976932-x64_74865ef2562006e51d7f9333b4a8d45b7a749dab.exe; }
  echo "f4d1d418d91b1619688a482680ee032ffd2b65e420c6d2eaecf8aa3762aa64c8  $SP1" | sha256sum -c -
  cabextract -q -d /tmp/mscms -F "amd64_microsoft-windows-icm-base_31bf3856ad364e35_6.1.7601.17514_none_80edefc3a002c386/mscms.dll" "$SP1"
  cp /tmp/mscms/amd64_*/mscms.dll path/to/androidprocmon_WIN64/
  cd path/to/androidprocmon_WIN64 && WINEDLLOVERRIDES="mscms=n,b" wine androidprocmon.exe
  ```


## Mac OSx
Suppose you have installed and configured:
- xCode
- QT (it should work fine with clang or gcc)

Perform next steps:
 1. Create dir to build project and change current dir to created one:
 
 ```shell
 $ cd ~
 
 $ mkdir proj
 
 $ cd proj
 ```
 
 2. Download sources to your project dir and browse to it:
 
 ```shell
 $ git clone https://github.com/coozoo/androidprocmon
 
 $ cd androidprocmon
 ```
 
 3. Try if it's compiling. Open QtCreator
 
 And open androidprocmon.pro
 
 4. Compile. In case of success continue if no try to find what's wrong.
 
 5. open MAC_build_RELEASE.sh and change variables if needed:
 
  - QT_DIR - path to your QT
  - BIN_DIR - folder to build
  
 6. make script executable and run this script
 
 `shell
 
 $ chmod 777 MAC_build_RELEASE.sh
 
 $ ./MAC_build_RELEASE.sh
 
 `
 
 If everything goes fine you will find deployed androidprocmon.app inside working dir.


## Linux
Currently no any release for linux because of different dependencies so it's (suppose I will add some for fedora and debian). But now you need to compile it:

Suppose you have installed QT5 (on fedora you can do that # dnf install qt5*):
 1. Create dir to build project and change current dir to created one:
 
 ```shell
 $ cd ~
 
 $ mkdir proj
 
 $ cd proj
 ```
 
 2. Download sources to your project dir and browse to it:
 
 ```shell
 $ git clone https://github.com/coozoo/androidprocmon
 
 $ cd androidprocmon
 ```
 3. Compile by executing next commands (maybe you need to use qmake if default is qt5):
 
 ```shell
 $ qmake-qt5
 
 $ make
 ```
