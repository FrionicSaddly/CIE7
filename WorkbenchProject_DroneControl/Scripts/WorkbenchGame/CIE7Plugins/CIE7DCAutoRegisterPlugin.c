[WorkbenchPluginAttribute(name: "CIE7 DC Auto Register", category: "CIE7", wbModules: {"ResourceManager"})]
class CIE7DCAutoRegisterPlugin : ResourceManagerPlugin
{
	protected void RegisterExtension(ResourceManager rm, string root, string ext)
	{
		array<string> files = {};
		FileIO.FindFiles(files.Insert, root, ext);
		PrintFormat("CIE7DCAutoRegister: %1 -> %2 files", ext, files.Count());

		foreach (string file : files)
		{
			if (rm.RegisterResourceFile(file, true))
				Print("CIE7DCAutoRegister OK: " + file);
			else
				Print("CIE7DCAutoRegister FAIL: " + file, LogLevel.ERROR);
		}
	}

	protected void RegisterAll(string root)
	{
		ResourceManager rm = Workbench.GetModule(ResourceManager);
		if (!rm)
		{
			Print("CIE7DCAutoRegister: ResourceManager missing", LogLevel.ERROR);
			Workbench.Exit(1);
			return;
		}

		RegisterExtension(rm, root, ".et");
		RegisterExtension(rm, root, ".conf");
		RegisterExtension(rm, root, ".layout");
		RegisterExtension(rm, root, ".st");
		RegisterExtension(rm, root, ".xob");
		RegisterExtension(rm, root, ".emat");
		RegisterExtension(rm, root, ".edds");
		Print("CIE7DCAutoRegister: finished");
	}

	override void RunCommandline()
	{
		string root = "C:/Users/frionic/Desktop/Arma_Gear_Export/GRAY_MOD/CIE7/WorkbenchProject_DroneControl";
		ResourceManager rm = Workbench.GetModule(ResourceManager);
		if (rm)
			rm.GetCmdLine("-root", root);

		RegisterAll(root);

		string autoclose = "1";
		if (rm)
			rm.GetCmdLine("-autoclose", autoclose);
		if (autoclose == "1")
			Workbench.Exit(0);
	}
}
