project "RPLab"
	kind "SharedLib"
	language "C++"
	targetdir ("%{wks.location}/bin/" .. outputdir .. "/%{prj.name}")
	objdir ("%{wks.location}/bin/" .. outputdir .. "/%{prj.name}/int")

	debugcommand ("%{wks.location}/bin/" .. outputdir .. "/platform/Platform.exe")
	debugdir "%{PhysicaLocation}/LabCore"

	--ignoredefaultlibraries { "libraries" }
	staticruntime "Off"

	files
	{
		"src/**.h",
		"src/**.cpp",
		"res/**"
	}

	dependson 
	{
		"LabCore-plt",
		"LabCore-ssh",
		"LabCore-scene"
	}

	includedirs
	{
		"%{IncludeDir.platform}",
		"%{IncludeDir.base}",
		"%{IncludeDir.glm}",
		"%{IncludeDir.imgui}",
		"%{IncludeDir.engine}",
		"%{IncludeDir.yaml}",
		"%{IncludeDir.pybind11}",
		"%{IncludeDir.cpython}",
		"%{IncludeDir.cpythonPCheaders}",
		"%{IncludeDir.labcore}",
		"%{IncludeDir.labcore_ssh}",
		"%{IncludeDir.labcore_scene}",
		"%{IncludeDir.labcore_plt}",
		"%{IncludeDir.entt}"
	}

	defines 
	{
		"IMGUI_API=__declspec(dllimport)",
		"PH_SHARED_BUILD",
		"PH_ENGINE_IMPORT", 
		"PH_LABCORE_IMPORT",
		"PH_PLATFORM_IMPORT",
		"YAML_CPP_STATIC_DEFINE",
		"LC_PLUGIN_PYTHON"
	}

	links
	{
		"yaml-cpp",
		"LabCore",
		"LabCore-ssh",
		"LabCore-scene",
		"LabCore-plt",
		"%{Library.platform}"
	}

	libdirs {
		"%{LibraryDir.cpython}"
	}

	postbuildcommands 
	{
		--"copy /b /y 'P:\\My Documents\\BRP\\GUI\\ProjectPhysica\\bin\\Debug-windows-x86_64\\RP-GUI\\RP-GUI.dll' 'P:\\My Documents\\BRP\\GUI\\ProjectPhysica\\bin\\Debug-windows-x86_64\\Platform'"
		"{COPYFILE} \"%{wks.location}/bin/" .. outputdir .. "/%{prj.name}/%{cfg.buildtarget.name}\" \"%{wks.location}/bin/" .. outputdir .. "/Platform\""
	}

	filter "system:windows"
		cppdialect "C++20"
		systemversion "latest"

		defines
		{
			"PH_PLATFORM_WINDOWS"
		}

	filter "configurations:Debug"
		defines "PH_DEBUG"
		runtime "Debug"
		symbols "on"


	filter "configurations:Release"
		defines "PH_RELEASE"
		runtime "Release"
		optimize "on"

	filter "configurations:Dist"
		defines "PH_DIST"
		runtime "Release"
		optimize "on"

		debugdir ("%{wks.location}/bin/" .. outputdir .. "/Platform")

	filter {"configurations:Dist", "system:windows"}
		postbuildcommands 
		{
			'robocopy "%{wks.location}/RPLab Project" "%{wks.location}/bin/' .. outputdir .. '/Platform/RPLab Project" /E /XD "redpitaya-sysroot" /NFL /NDL /NJH /NJS /NC /NS',
			'if %ERRORLEVEL% LEQ 7 exit /B 0'
		}