# Developing Qudiv

Open the repository folder in Visual Studio with C++ CMake tools, or use VS Code with CMake Tools and the MSVC developer environment. Select the debug or release preset. The old Qudiv.slnx and v145 application project have been replaced by CMake targets. Visual Studio can also generate a solution with `cmake -S . -B build/vs` using its default Visual Studio generator.

Keep mathematical conventions explicit. Include a small independent reference or identity test with each numerical change. Run both presets before review. Keep build products under build/ and submit changes on a branch.
