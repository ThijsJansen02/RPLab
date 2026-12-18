outputdir = "%{cfg.buildcfg}-%{cfg.system}-%{cfg.architecture}"
PhysicaLocation = "%{wks.location}/LabCore"
externalincludename = "LabCore"

workspace "RPLab"
    architecture "x64"
    configurations
    {
        "Debug",
        "Release",
        "Dist"
    }
    startproject "RPLab"

group "LabCore"
include "LabCore/buildoptions/externalworkspace.lua"
group ""

    
group "RPLab"
    include "RPLab"
group ""



