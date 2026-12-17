import {createHash} from 'node:crypto';
import {execFileSync} from 'node:child_process';
import {readFileSync,writeFileSync,existsSync} from 'node:fs';
import {resolve,join} from 'node:path';
import {fileURLToPath} from 'node:url';

const root=fileURLToPath(new URL('.',import.meta.url));
const cwd=resolve(process.argv[2]??join(root,'../OpenSWBF2'));
const git=(...args)=>execFileSync('git',args,{cwd,encoding:'latin1'});
const revision='896dd36baaec71a6abbad7a366e8f38aeae9e6a0';
if(git('rev-parse','HEAD').trim()!==revision)throw Error('Expected OpenSWBF2 '+revision);
const dir='src/Battlefront2/Source/';
const normalize=s=>s.replaceAll('\r\n','\n');
const previous=new Set(["bdc97fb08fc12dbf5d908515b32ec5ccbdea8e263cb3bb0fddd35cd475390f76","8a19c6793546813c079f36f5ad8c894e2be689b341a413b1de29538187285a33","2287caf97a5046c15e4fc1f3089352056be1aac2517c451401dd9a1ebb5a98d1","5d35c7828c376a8c60660a45a4de112da4f8edc3001680a84ded2dbbeb7e6cd6","0d88cda741ed8b03fdcc9f76a3f466267f6803aea4243fbd74b1561d7d1daea2","d9c5ef1ab9f6dddae881e3cf3bb4ee6ddceaa041852e4264ba2fee19e976f7c7","c520acd0ec56b3c419144de8c7969e75729dbd1b15b4e166038587bd1b5dd9ca","ba8f51b50c66b190c4fda3c882e0eca9b1ad402017b2b7c551f3a5160a05d963"]);
const writes=[];
for(const file of ['CameraManager.cpp','PlayerController.cpp','UnitController.cpp','Character.cpp','VehicleSpawn.cpp']){
  const path=join(cwd,dir,file);
  const original=normalize(git('show','HEAD:'+dir+file));
  const current=readFileSync(path,'latin1');
  const source=file==='CameraManager.cpp'
    ? original.replace('// GLOBAL: SWBF2 0x007b27e0','#include "CommanderCamera.inl"\n\n$&')
      .replace('CameraManager::~CameraManager()\n{','$&\n    Commander::Reset();')
      .replace('        mCurGameCamera[mUpdatedCameraId]->SetupIconVisibility(mUpdatedCameraId);',
        '$&\n        if (mUpdatedCameraId == 0)\n            Commander::Update(mRedCamera[0], fDeltaTime, IsChaseMode(0), bScope);')
    : file==='Character.cpp'
    ? original.replace('bool Character::Update(float fDeltaTime)', 'namespace Commander { bool RouteSpawn(Character*,int,int); void CountSpawn(Character*,int); }\n\n$&')
      .replace('    Spawn(mPost->GetMatrixOnSpawnPath(mTeamNumber != GetTeam(mPost->GetGameObject())));',
        '    if (Commander::RouteSpawn(this,iAIAlive,netNumBots)) return true;\n    const int commanderPost=mPost->GetIndex();\n$&\n    Commander::CountSpawn(this,commanderPost);')
    : file==='VehicleSpawn.cpp'
    ? original.replace('bool VehicleSpawn::Update(float fDeltaTime)', 'namespace Commander { bool ServicePad(VehicleSpawn*,float); }\n\n$&')
      .replace('        UpdateSpawn(fDeltaTime);','        if (!Commander::ServicePad(this,fDeltaTime)) UpdateSpawn(fDeltaTime);')
    : file==='UnitController.cpp'
    ? original.replace('void UnitController::UpdateHighLevel()', 'namespace Commander { bool Move(UnitController* bot); }\n\n$&')
      .replace('    mLowLevelUpdateSkipDt = dt + mLowLevelUpdateSkipDt;', '    Commander::Move(this);\n    mLowLevelUpdateSkipDt = dt + mLowLevelUpdateSkipDt;')
      .replace('    CommandFsm::FSMUpdate(dt, false);','    if (!Commander::Move(this)) CommandFsm::FSMUpdate(dt, false);')
    : original.replace('void PlayerController::Update(float dt)','namespace Commander { bool Blocks(const Controllable* owner); }\n\n$&')
      .replace('if (((1 << iJoystick) & PlayerController::sEnabled) == 0)',
        'if (((1 << iJoystick) & PlayerController::sEnabled) == 0 || Commander::Blocks(mOwner))');
  if(normalize(current)===source)continue;
  if(normalize(current)!==original)throw Error('Unexpected local changes in '+path);
  const raw=current;
  const lines=raw.split('\n');
  let i=0;
  const updated=source.split('\n').map(line=>{
    if(i<lines.length && lines[i].replace(/\r$/,'')===line)return lines[i++];
    if(line.includes('Commander::Blocks(mOwner)')||line.includes('!Commander::Move(this)')||line.includes('!Commander::ServicePad('))i++;
    return line+(lines[i]?.endsWith('\r')?'\r':'');
  }).join('\n');
  if(normalize(updated)!==source)throw Error('Integration failed');
  writes.push([path,updated]);
}
for(const file of ['CommanderCamera.inl','CommanderRig.h','CommanderSelection.h','CommanderOrders.inl','CommanderSupply.h','CommanderSupply.inl','CommanderPanel.inl']){
  const path=join(cwd,dir,file);
  const source=readFileSync(join(root,'src',file),'latin1');
  // Permit updates from the published C1 files while protecting local edits.
  const installed=existsSync(path)?normalize(readFileSync(path,'latin1')):null;
  if(installed!==null && installed!==normalize(source) &&
     !previous.has(createHash('sha256').update(installed).digest('hex')))
    throw Error('Reconcile local changes in '+path+' before applying.');
  writes.push([path,source]);
}
for(const [path,source] of writes)writeFileSync(path,source,'latin1');
console.log('Commander sources prepared in '+cwd);
