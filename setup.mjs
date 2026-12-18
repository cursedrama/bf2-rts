import {execFileSync} from 'node:child_process';
import {existsSync} from 'node:fs';
import {join,resolve} from 'node:path';
import {createInterface} from 'node:readline/promises';
import {fileURLToPath} from 'node:url';

const root=fileURLToPath(new URL('.',import.meta.url));
const engine=resolve(root,'../OpenSWBF2');
const revision='896dd36baaec71a6abbad7a366e8f38aeae9e6a0';
const run=(exe,args,cwd=engine)=>execFileSync(exe,args,{cwd,stdio:'inherit'});
const output=(exe,args)=>execFileSync(exe,args,{encoding:'utf8'}).trim();

async function setup(){
  if (Number(process.versions.node.split('.')[0])<18) throw Error('Install Node.js LTS (18 or newer).');
  try { output('git',['--version']); } catch { throw Error('Install Git for Windows and reopen Setup.bat.'); }
  const finder=join(process.env['ProgramFiles(x86)'],'Microsoft Visual Studio','Installer','vswhere.exe');
  if (!existsSync(finder)) throw Error('Install Visual Studio with Desktop development with C++.');
  const vs=output(finder,['-latest','-products','*','-version','[16,18)','-requires',
    'Microsoft.VisualStudio.Component.VC.Tools.x86.x64','-property','installationPath','-utf8']);
  if (!vs) throw Error('Install Visual Studio 2022 with Desktop development with C++.');
  const msbuild=join(vs,'MSBuild','Current','Bin','amd64','MSBuild.exe');
  if (!existsSync(msbuild)) throw Error('Missing '+msbuild);
  const flags=['/p:Configuration=Release','/v:minimal','/clp:ErrorsOnly'];
  if (output(msbuild,['-version','-nologo']).startsWith('16.'))
    flags.push('/p:PlatformToolset=v142','/p:WindowsTargetPlatformVersion=10.0.19041.0');
  let data=process.env.SWBF2_GAMEDATA;
  if (!data) {
    const input=createInterface({input:process.stdin,output:process.stdout});
    try { data=await input.question('Paste the full GameData folder path and press Enter: '); }
    finally { input.close(); }
  }
  data=data.trim().replace(/^"|"$/g,'');
  if (!data || !existsSync(join(data,'data','_lvl_pc','mission.lvl')))
    throw Error('Cannot find data\\_lvl_pc\\mission.lvl. Select the 2005 game’s GameData folder.');
  process.env.SWBF2_GAMEDATA=resolve(data);
  delete process.env.SWBF2_VENDOR_X64;
  delete process.env.SWBF2_NOSTAGE;
  if (!existsSync(engine)) {
    console.log('Downloading OpenSWBF2...');
    run('git',['clone','--no-checkout','https://github.com/OpenSWBF2/OpenSWBF2.git',engine],root);
    run('git',['checkout','--detach',revision]);
  }
  if (!existsSync(join(engine,'.git')) || output('git',['-C',engine,'rev-parse','HEAD'])!==revision)
    throw Error('Unexpected OpenSWBF2 folder. Extract bf2-rts into a new empty parent folder and retry.');
  console.log('Preparing game data and dependencies. The first build can stay quiet for several minutes while compiling shaders. Please wait.');
  run(msbuild,['BattlefrontII.sln','/t:BattlefrontII','/p:Platform=Win64',...flags]);
  run(process.execPath,[join(root,'apply.mjs'),engine],root);
  console.log('Building Commander...');
  run(msbuild,['BattlefrontII.vcxproj','/p:Platform=x64','/p:BuildProjectReferences=false',
    '/p:TargetName=BF2CommanderFleet','/p:SWBF2_NOSTAGE=true',...flags]);
  const out=join(engine,'bin','Win64','Release');
  for (const file of ['BF2CommanderFleet.exe','data/_lvl_pc/mission.lvl'])
    if (!existsSync(join(out,file))) throw Error('Missing output '+file);
}
setup().catch(error=>{console.error(error.message);process.exitCode=1;});
