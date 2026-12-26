"""Run the production transfer functions with mocked Flash on Windows/MSVC.

Usage: python tests/test_flash_transfer.py [path/to/application.bin]
The ARM-specific jump/interrupt code is covered by the Keil build, not this test.
"""
from pathlib import Path
import os
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "MDK-ARM/Objects/review/tests"
OUT.mkdir(parents=True, exist_ok=True)

main = (ROOT / "Core/Inc/main.h").read_text(encoding="utf-8")
boot = (ROOT / "BSP/BootLoader/bootloader.c").read_text(encoding="utf-8")
flash = (ROOT / "BSP/W25Q64/W25Q64.c").read_text(encoding="utf-8")
constants = main[main.index("#define STM32_PAGE_NUM"):main.rindex("#endif")]
production = (
    constants
    + boot[boot.index("void bootloader_cmdInfo(void)\n{"):
           boot.index("/* Do not return to a C stack frame")]
    + boot[boot.index("uint16_t xmodeCRC(uint8_t *data, uint16_t datalen)\n{"):]
    + flash[flash.index("void W25Q64_BufferWrite("):
            flash.index("void W25Q64_ReadData(")]
)
(OUT / "production.inc").write_text(production, encoding="utf-8")

vswhere = Path(os.environ["ProgramFiles(x86)"]) / "Microsoft Visual Studio/Installer/vswhere.exe"
vs = subprocess.check_output(
    [str(vswhere), "-latest", "-products", "*", "-requires",
     "Microsoft.VisualStudio.Component.VC.Tools.x86.x64", "-property", "installationPath"],
    text=True,
).strip()
vcvars = Path(vs) / "VC/Auxiliary/Build/vcvars32.bat"
exe = OUT / "flash_transfer_test.exe"
command = (
    f'@call "{vcvars}" >nul\n'
    f'@cl /nologo /utf-8 /W3 /D_CRT_SECURE_NO_WARNINGS '
    f'/I"{OUT}" /Fo"{OUT / "flash_transfer_test.obj"}" '
    f'/Fe"{exe}" "{ROOT / "tests/flash_transfer_harness.c"}"\n'
    '@exit /b %errorlevel%\n'
)
build = OUT / "build.cmd"
build.write_text(command, encoding="utf-8")
subprocess.run(["cmd.exe", "/d", "/c", str(build)], check=True, cwd=OUT)
subprocess.run([str(exe), *sys.argv[1:]], check=True, cwd=ROOT)
