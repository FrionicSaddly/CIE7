[WorkbenchPluginAttribute(name: "CIE7 DC Register Resources", category: "CIE7")]
class CIE7DCRegisterResourcesMenuPlugin : WorkbenchPlugin
{
	protected void RegisterExtension(ResourceManager rm, string root, string ext)
	{
		array<string> files = {};
		FileIO.FindFiles(files.Insert, root, ext);
		PrintFormat("CIE7DCRegisterResources: %1 -> %2 files", ext, files.Count());
		foreach (string file : files)
		{
			if (rm.RegisterResourceFile(file, true))
				Print("CIE7DCRegisterResources OK: " + file);
			else
				Print("CIE7DCRegisterResources FAIL: " + file, LogLevel.ERROR);
		}
	}

	override void Run()
	{
		ResourceManager rm = Workbench.GetModule(ResourceManager);
		if (!rm)
		{
			Print("CIE7DCRegisterResources: ResourceManager missing", LogLevel.ERROR);
			return;
		}
		string root = "C:/Users/frionic/Desktop/Arma_Gear_Export/GRAY_MOD/CIE7/WorkbenchProject_DroneControl";
		RegisterExtension(rm, root, ".et");
		RegisterExtension(rm, root, ".conf");
		RegisterExtension(rm, root, ".layout");
		RegisterExtension(rm, root, ".st");
		RegisterExtension(rm, root, ".xob");
		RegisterExtension(rm, root, ".emat");
		RegisterExtension(rm, root, ".edds");
		Print("CIE7DCRegisterResources: finished");
	}
}