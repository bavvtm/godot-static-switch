#!/usr/bin/env python
import os
import shutil
import subprocess
import glob

from SCons.Script import ARGUMENTS, BoolVariable, Environment, Exit, Variables

customs = [os.path.abspath(path) for path in ["custom.py"] if os.path.exists(path)]
opts = Variables(customs, ARGUMENTS)
env = Environment(options=opts)

opts.Add("pkg", "Comma-separated packages to build (e.g. rapier2d,box2d or all)", "")
opts.Add(BoolVariable("clean_build", "Clean build and cache directories", False))
opts.Update(env)

# devkitPro
dkp = os.environ.get("DEVKITPRO", "/opt/devkitpro")
bin_path = "{}/devkitA64/bin".format(dkp)
env["CC"] = "{}/aarch64-none-elf-gcc".format(bin_path)
env["CXX"] = "{}/aarch64-none-elf-g++".format(bin_path)
env["AR"] = "{}/aarch64-none-elf-ar".format(bin_path)
env["RANLIB"] = "{}/aarch64-none-elf-ranlib".format(bin_path)
env["NM"] = "{}/aarch64-none-elf-nm".format(bin_path)
env["OBJCOPY"] = "{}/aarch64-none-elf-objcopy".format(bin_path)

arch = ["-march=armv8-a+crc+crypto", "-mtune=cortex-a57", "-mtp=soft", "-fPIE"]
env.Prepend(CCFLAGS=arch + ["-ffunction-sections", "-fdata-sections", "-ffp-contract=off", "-pipe"])
env.Prepend(CPPPATH=[f"{dkp}/portlibs/switch/include", f"{dkp}/libnx/include"])
env.Prepend(CPPFLAGS=["-isystem", "{}/libnx/include".format(dkp)])
env.Prepend(LIBPATH=[f"{dkp}/portlibs/switch/lib", f"{dkp}/libnx/lib"])
env.Prepend(LINKFLAGS=arch + [f"-specs={dkp}/libnx/switch.specs", "-Wl,--gc-sections"])

env.Append(CPPDEFINES=[
  "__SWITCH__",
  "HOMEBREW_ENABLED",
  "HORIZON_ENABLED",
])

# build
if env["clean_build"] and os.path.exists("build"):
  shutil.rmtree("build")

root_dir = Dir("#").abspath
env["BUILD_DIR"] = os.path.join(root_dir, "build")

def package_extension(env, pkg_dir, pkg_name, built_a_path, out_name=None, sub_dir=None):
  archive_name = out_name or pkg_name
  dest_dir = os.path.join(env["BUILD_DIR"], sub_dir) if sub_dir else env["BUILD_DIR"]
  os.makedirs(dest_dir, exist_ok=True)

  out_a = os.path.join(dest_dir, f"lib{archive_name}.a")
  shutil.copy2(built_a_path, out_a)

  for shim_cpp in sorted(glob.glob(os.path.join(pkg_dir, "*_shim.cpp"))):
    shim_base = os.path.splitext(os.path.basename(shim_cpp))[0]
    shim_o = os.path.join(dest_dir, f"{shim_base}.switch.arm64.o")
    cmd = (
      [env["CXX"]]
      + list(env["CCFLAGS"])
      + list(env["CXXFLAGS"])
      + list(env["CPPFLAGS"])
      + [f"-I{p}" for p in env["CPPPATH"]]
      + ["-c", shim_cpp, "-o", shim_o]
    )
    subprocess.check_call(cmd)
    subprocess.check_call([env["AR"], "rcs", out_a, shim_o])
    os.remove(shim_o)

  shutil.copy2(os.path.join(pkg_dir, f"{pkg_name}.json"), os.path.join(dest_dir, f"{pkg_name}.json"))

env.AddMethod(package_extension, "PackageExtension")

available_pkgs = sorted([
  d for d in os.listdir(root_dir)
  if d != "loader" and os.path.isdir(os.path.join(root_dir, d)) and os.path.exists(os.path.join(root_dir, d, "SCsub"))
])

req_pkg = env["pkg"].strip()
if not req_pkg:
  print("Usage: scons pkg=<name1,name2|all> [clean_build=1]")
  print("Available packages:", ", ".join(available_pkgs))
  Exit(1)

os.makedirs(env["BUILD_DIR"], exist_ok=True)

targets = available_pkgs if req_pkg == "all" else [p.strip() for p in req_pkg.split(",") if p.strip()]
Export("env")

for pkg in targets:
  SConscript(os.path.join(root_dir, pkg, "SCsub"))
