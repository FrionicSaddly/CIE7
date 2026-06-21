@echo off
set WB="C:\Program Files (x86)\Steam\steamapps\common\Arma Reforger Tools\Workbench\ArmaReforgerWorkbenchSteamDiag.exe"
set PROFILE="C:\Users\frionic\Documents\My Games\ArmaReforgerWorkbench"
set GPROJ="C:\Users\frionic\Desktop\Arma_Gear_Export\GRAY_MOD\CIE7\WorkbenchProject\addon.gproj"
set ADDONS="C:\Users\frionic\Desktop\Arma_Gear_Export\GRAY_MOD\CIE7\WorkbenchProject,C:\Program Files (x86)\Steam\steamapps\common\Arma Reforger\addons,C:\Users\frionic\Documents\My Games\ArmaReforger\addons\RHS-ContentPack01_1337C0DE5DABBEEF,C:\Users\frionic\Documents\My Games\ArmaReforger\addons\RHS-ContentPack02_BADC0DEDABBEDA5E,C:\Users\frionic\Documents\My Games\ArmaReforger\addons\RHS-StatusQuo_595F2BF2F44836FB"
start "" %WB% -profile %PROFILE% -gproj %GPROJ% -gprojConfig PC -addonsDir %ADDONS% -wbModule=ResourceManager -run
echo Workbench Resource Manager opened for CIE7 Gear.
echo In Resource Browser: right-click project - Register and Publish All
echo Then: Addon Builder - Build
echo After Build run BUILD_CIE7.bat again to copy into addons folder.
