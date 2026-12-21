# Offline Proxy
The scope of the Offline Proxy is to provide patching abilities to perform modifications and fixes in Brave Frontier Windows 8+ game binary.

The proxy builts itself as a dynamic library (libcurl.dll) which is replaced from the existing cURL library, by doing so, the proxy can install the patches before the game startup, specifically during dynamic library loading of the game, while being transparent without modifying any existing game code.

In order to being compatible with the latest toolchain that supports building an application for Windows 8 (APPX), we target Visual Studio 2015 or greater with C++11.

## Features
The proxy can allow the following patches:
- Replace game IP to redirect to a custom server
- Replace game URLs to a custom server
- Automatically startup/inject the offline server code, which can be used to deploy a standalone offline mod
- Modify the FPS cap of the game
- (FUTURE): Suspend MainScreen scene for automatic game resource download/patching
- (FUTURE): Stream resources directly from .zip file

## Compatibility
- **Operating System**: Windows 8 or later (32-bit only)

## Requirements
To build the offline proxy, you’ll need the following tools:
- **Compiler**: Visual Studio 2022+ or MinGW
- **Build System**: CMake 3.20 or later
- **Dependencies**: Ensure `vcpkg` is installed and configured (see Building section for details), with `libcurl` available.

## Source layout
- detours: This directory contains a mirror of Microsoft detours, the library used to perform WINAPI hooks
- OfflineMod.win32: The source code of the proxy, this contains the common definitions and files
- OfflineMod.win32/patch: This contains the specific patches that can be applied

## Building the Offline Proxy
Follow these steps to clone, configure, and build the offline proxy. This will generate `libcurl.dll`, which is necessary for the proxy to function.

1. **Clone the Repository** 
   Use Git to clone the repository:
   ```bash
   git clone https://github.com/decompfrontier/offline-proxy
   ```

2. **Set Up the Build Directory** 
   Create and navigate to a build directory within the cloned repository:
   ```bash
   cd offline-proxy
   mkdir build
   cd build
   ```

3. **Configure the Build with CMake** 
   Use CMake with a preset to configure the project. 

    We reccomend using the debug preset for development and debugging, while using
    the deploy only by the CI or when a release applies. (See "Build Presets" for more info)
   
   For example, for testing with Visual Studio 2015, run:
   ```bash
   cmake --preset debug-vs2015 ../
   ```

4. **Build the Project** 
   Compile the project to generate `libcurl.dll`:
   ```bash
   cmake --build . --config Debug
   ```
   - After a successful build, you’ll find `libcurl.dll` in the `bin/` directory of your `build` folder.

### Build Presets
CMake presets allow you to configure the build for different purposes and compilers. Choose the preset that matches your needs:

| Preset Name     | Description                                                                      |
|-----------------|----------------------------------------------------------------------------------|
| debug-vs2022 | Builds the proxy for debugging with Visual Studio 2022 |
| debug-vs2026 | Builds the proxy for debugging with Visual Studio 2026 |
| debug-mingw | Builds the proxy for debugging with MinGW (GCC) |
| deploy-vs2022 | Builds the proxy for a release with Visual Studio 2022 |
| deploy-vs2026 | Builds the proxy for a release with Visual Studio 2026 |
| deploy-mingw | Builds the proxy for a release with MinGW (GCC) |
   
`debug-*` preset (used in the example above) is recommended for initial testing and development. Adjust the preset and configuration (`Debug` or `RelWithDebInfo`) based on your deployment or testing needs.
`deploy-*` is usually intended for CI or a release, we reccomend to not use them.

## Configuration
This is a list of supported configurations: (INI format)

| Section  | Name | Description | Allowed values | Default value |
| -------- | ---- | ----------- | -------------- | ------------- |
| feature | https   | Enable secure communication with the game server (HTTPS) | true/false | false |
| feature | diagnostics | Enable logging to console/file | true/false | true |
| feature | deployMode | Enables loading an offline mod server (gimuserver.dll) | true/false | false |
| config | fps | Default FPS configuration if the server does not answer | a number | 30 |
| config | logFile | Name of the logging file to be stored in disk | string | proxy.log |
| connect | ip | Game server IP | string | 127.0.0.1 |
| connect | port | Game server port | a number | 9960 |
| allowlist | id[1...n] | List of domains that are allowed to be connected to the outside world (and not redirected to the game server) | a domain | |

For the rules of the allowlist, each line (start with idXXX) can contain a domain to be allowed

### Extra: FPS cap server probe
The offline-proxy fetches the desired cap at startup via
`GET http://api-sl.bfww.gumi.sg/offline_mod/fps_cap`. 

The server returns a bare integer in the body; the client applies it on the first valid `Render` call. If the
probe fails (server down, timeout, unreachable) the configuration
`config.fps` value remains in effect — the cap is never *un-capped*
by a missing server, just stuck at the build default.

## Next Steps: Building the Game Client
Once you’ve successfully built the offline proxy and obtained `libcurl.dll`, refer to the Brave Frontier offline mod documentation for instructions on integrating the proxy with the game client and setting up the local server. This typically involves:
- Copying `libcurl.dll` to the appropriate directory in your Brave Frontier installation.
- Create a new configuration file (proxy.ini) that contains the configuration of the proxy
- Install the proxy inside the game directory

For specific guidance, consult the decompfrontier documentation.

## License
This project is licensed under the GNU Affero General Public License (AGPL) 3.0 or later. For more details, see the `LICENSE` file in the repository.
