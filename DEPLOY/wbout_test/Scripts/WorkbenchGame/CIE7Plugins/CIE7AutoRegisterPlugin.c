[WorkbenchPluginAttribute(name: "CIE7 Auto Register", category: "CIE7", wbModules: {"ResourceManager"})]
class CIE7AutoRegisterPlugin : ResourceManagerPlugin
{
	protected void RegisterExtension(ResourceManager rm, string root, string ext)
	{
		array<string> files = {};
		FileIO.FindFiles(files.Insert, root, ext);
		PrintFormat("CIE7AutoRegister: %1 -> %2 files", ext, files.Count());
		foreach (string file : files)
		{
			if (rm.RegisterResourceFile(file, true))
				Print("CIE7AutoRegister OK: " + file);
			else
				Print("CIE7AutoRegister FAIL: " + file, LogLevel.ERROR);
		}
	}

	override void RunCommandline()
	{
		ResourceManager rm = Workbench.GetModule(ResourceManager);
		if (!rm)
		{
			Print("CIE7AutoRegister: ResourceManager missing", LogLevel.ERROR);
			Workbench.Exit(1);
			return;
		}

		string root = "$CIE7Gear:";
		string mode = "all";
		rm.GetCmdLine("-root", root);
		rm.GetCmdLine("-mode", mode);

		if (mode == "png" || mode == "all")
		{
			RegisterExtension(rm, root, ".png");
			RegisterExtension(rm, root, ".tga");
		}
		if (mode == "edds" || mode == "all")
		{
			RegisterExtension(rm, root, ".edds");
		}
		if (mode == "assets" || mode == "all")
		{
			RegisterExtension(rm, root, ".emat");
			RegisterExtension(rm, root, ".fbx");
			RegisterExtension(rm, root, ".et");
		}

		string autoclose = "1";
		rm.GetCmdLine("-autoclose", autoclose);
		if (autoclose == "1")
			Workbench.Exit(0);
	}
}
