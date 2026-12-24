"""Ghi môi trường thí nghiệm vào results/env.json (Windows). Thư mục khác: thêm tên làm tham số."""
import json
import os
import platform
import subprocess
import sys


def ps(cmd):
    r = subprocess.run(["powershell", "-NoProfile", "-Command", cmd], capture_output=True, text=True)
    return r.stdout.strip()


def main():
    cpu = json.loads(ps("Get-CimInstance Win32_Processor | Select-Object Name,NumberOfCores,"
                        "NumberOfLogicalProcessors,L2CacheSize,L3CacheSize | ConvertTo-Json"))
    ram = json.loads(ps("$m=Get-CimInstance Win32_PhysicalMemory; @{gb=($m|Measure-Object Capacity -Sum).Sum/1GB;"
                        "mhz=@($m.Speed);modules=@($m).Count} | ConvertTo-Json"))
    import matplotlib, numpy, pandas
    info = {
        "cpu": cpu, "ram": ram,
        "disk": ps("(Get-PhysicalDisk | Select-Object -First 1).FriendlyName"),
        "os": ps("(Get-CimInstance Win32_OperatingSystem).Caption") + " " + platform.version(),
        "power_plan": ps("(powercfg /getactivescheme)"),
        "compiler": subprocess.run(["g++", "--version"], capture_output=True, text=True).stdout.splitlines()[0],
        "flags": "-std=c++17 -O3 -march=native -fopenmp -static",
        "openmp": subprocess.run("echo | g++ -fopenmp -dM -E -x c++ - | findstr _OPENMP", shell=True,
                                 capture_output=True, text=True).stdout.split()[-1],
        "python": sys.version.split()[0], "numpy": numpy.__version__,
        "pandas": pandas.__version__, "matplotlib": matplotlib.__version__,
    }
    out = sys.argv[1] if len(sys.argv) > 1 else "results"
    os.makedirs(out, exist_ok=True)
    with open(out + "/env.json", "w", encoding="utf-8") as f:
        json.dump(info, f, ensure_ascii=False, indent=2)
    print(json.dumps(info, ensure_ascii=False, indent=2))


if __name__ == "__main__":
    main()
