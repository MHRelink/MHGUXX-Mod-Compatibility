"""Regenerate six Relink particle effects offline from the original texture sheets.

A normal WASM package build uses the reviewed exports and needs no .NET SDK.
The optional source export uses Effekseer tag 1808 and .NET SDK 10.
"""
import argparse
import hashlib
from pathlib import Path
import shutil
import subprocess
from tempfile import TemporaryDirectory

import textures

HERE = Path(__file__).resolve().parent
CORE = Path('Dev/Editor/EffekseerCore')
# The upstream conditional for a build without Python is spelled this way.
PROJECT = """<Project Sdk="Microsoft.NET.Sdk">
  <PropertyGroup>
    <OutputType>Exe</OutputType>
    <TargetFramework>net10.0</TargetFramework>
    <AllowUnsafeBlocks>true</AllowUnsafeBlocks>
    <DefineConstants>DOTNET_STARNDARD</DefineConstants>
    <EnableDefaultEmbeddedResourceItems>false</EnableDefaultEmbeddedResourceItems>
  </PropertyGroup>
  <ItemGroup>
    <Reference Include="Newtonsoft.Json" HintPath="$(MSBuildBinPath)/Newtonsoft.Json.dll" />
  </ItemGroup>
</Project>
"""
# These compiler imports are unused by the binary exporter. Remove them
# from the private copy only. No changes to the external editor checkout.
UNUSED = {
    'Binary/GpuParticlesValues.cs': ('using Microsoft.Scripting.Utils;', 'using static IronPython.Modules._ast;'),
    'Data/EffectLODValues.cs': ('using IronPython.Modules;',),
    'Data/Value/IntWithInifinite.cs': ('using static IronPython.Runtime.Profiler;',),
    'IO/EfkPkg.cs': ('using Microsoft.Scripting.Utils;',),
    'Script/Compiler.cs': ('using ph = IronPython.Hosting;', 'using pr = IronPython.Runtime;'),
}


def inventory(root):
    return {p.relative_to(root): hashlib.sha256(p.read_bytes()).digest()
            for p in root.rglob('*') if p.is_file()}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('effekseer', type=Path, help='Effekseer 1.80.8 editor source root')
    parser.add_argument('--out', type=Path, help='save a separate copy to a new directory')
    args = parser.parse_args()
    source = args.effekseer.resolve()/CORE
    if not (source/'Core.cs').is_file():
        parser.error(f'missing {source}/Core.cs')
    if args.out and args.out.exists():
        parser.error('--out must be a new directory')
    with TemporaryDirectory(prefix='fz-efk-') as temp:
        work = Path(temp)
        core = work/'core'
        shutil.copytree(source,core,ignore=shutil.ignore_patterns('bin','obj'))
        for name, imports in UNUSED.items():
            p = core/name
            data = p.read_text('utf-8-sig')
            for item in imports:
                data = data.replace(item+'\n','')
            p.write_text(data, encoding='utf-8')
        (work/'writer.csproj').write_text(PROJECT, encoding='utf-8')
        (work/'NuGet.Config').write_text('<configuration><packageSources><clear/></packageSources></configuration>')
        shutil.copyfile(HERE/'Program.cs', work/'Program.cs')
        output = work/'effects'
        textures.build(output)
        subprocess.run(['dotnet','build','-c','Release','--nologo','-clp:ErrorsOnly'],cwd=work,check=True)
        subprocess.run(['dotnet','bin/Release/net10.0/writer.dll',output],cwd=work,check=True)
        expected = inventory(textures.ROOT/'effects')
        actual = inventory(output)
        if args.out:
            shutil.copytree(output,args.out)
        if actual != expected:
            changed = sorted(str(k) for k in expected.keys() | actual.keys() if expected.get(k)!=actual.get(k))
            raise SystemExit('Different from the checked-in exports: '+', '.join(changed))
        print(f'PASS Effekseer offline export | {len(actual)} identical files')


if __name__=='__main__':
    main()
