cmake --build build --config Release --parallel
cmake --install build --config Release --component portable --prefix ./gclient-build
pause