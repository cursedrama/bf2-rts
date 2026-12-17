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
const writes=[];
for(const file of ['CameraManager.cpp','PlayerController.cpp']){
  const path=join(cwd,dir,file);
  const original=normalize(git('show','HEAD:'+dir+file));
  const current=readFileSync(path,'latin1');
  const source=file==='CameraManager.cpp'
    ? original.replace('// GLOBAL: SWBF2 0x007b27e0','#include "CommanderCamera.inl"\n\n$&')
      .replace('CameraManager::~CameraManager()\n{','$&\n    Commander::Reset();')
      .replace('        mCurGameCamera[mUpdatedCameraId]->SetupIconVisibility(mUpdatedCameraId);',
        '$&\n        if (mUpdatedCameraId == 0)\n            Commander::Update(mRedCamera[0], fDeltaTime, IsChaseMode(0), bScope);')
    : original.replace('void PlayerController::Update(float dt)','namespace Commander { bool Blocks(const Controllable* owner); }\n\n$&')
      .replace('if (((1 << iJoystick) & PlayerController::sEnabled) == 0)',
        'if (((1 << iJoystick) & PlayerController::sEnabled) == 0 || Commander::Blocks(mOwner))');
  if(normalize(current)===source)continue;
  if(normalize(current)!==original)throw Error('Unexpected local changes in '+path);
  writes.push([path,current.includes('\r\n')?source.replaceAll('\n','\r\n'):source]);
}
for(const file of ['CommanderCamera.inl','CommanderRig.h']){
  const path=join(cwd,dir,file);
  const source=readFileSync(join(root,'src',file),'latin1');
  if(existsSync(path)&&normalize(readFileSync(path,'latin1'))!==normalize(source))
    throw Error('Reconcile local changes in '+path+' before applying.');
  writes.push([path,source]);
}
for(const [path,source] of writes)writeFileSync(path,source,'latin1');
console.log('Commander sources prepared in '+cwd);
