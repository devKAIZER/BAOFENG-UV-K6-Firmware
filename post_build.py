Import("env")
import shutil
import os
import glob
import datetime

def postBuild(source, target, env):
    print("Running postBuild script:")
    binFile = target[0].get_abspath()
    print("Bin file Path:", binFile)
    projectDir = os.getcwd()
    outDir = os.path.join(projectDir, "out")
    print("Project directory:", projectDir)
    print("Out directory:", outDir)

    # Build version from PlatformIO environment if present
    version = env.get("KZR_VERSION", "alpha")
    now = datetime.datetime.now()
    timeStr = now.strftime("%Y%m%d%H%M")

    outFile = os.path.join(outDir, f"bfk6-kzr-{version}-{timeStr}.bin")

    # create out directory if it doesn't exist
    if not os.path.exists(outDir):
        os.makedirs(outDir)

    # Remove old releases to keep only the latest artifacts
    files = glob.glob(os.path.join(outDir, "bfk6-kzr-*.bin"))
    for f in files:
        print("Removing old artifact:", f)
        os.remove(f)

    shutil.copy(binFile, outFile)
    print("Copied firmware to:", outFile)


env.AddPostAction("$BUILD_DIR/${PROGNAME}.bin", postBuild)
