import {createHash} from 'node:crypto';
import {execFileSync} from 'node:child_process';
import {readFileSync,writeFileSync,existsSync,mkdirSync} from 'node:fs';
import {resolve,join} from 'node:path';
import {fileURLToPath} from 'node:url';

const root=fileURLToPath(new URL('.',import.meta.url));
const cwd=resolve(process.argv[2]??join(root,'../OpenSWBF2'));
const git=(...args)=>execFileSync('git',args,{cwd,encoding:'latin1'});
const revision='896dd36baaec71a6abbad7a366e8f38aeae9e6a0';
if(git('rev-parse','HEAD').trim()!==revision)throw Error('Expected OpenSWBF2 '+revision);
const dir='src/Battlefront2/Source/';
const normalize=s=>s.replaceAll('\r\n','\n');
const previous=new Set(["2710a7a183cde38b9a6375677bab4e8f969c30d3d2feb297ed56a39a5408f151","b1b45a438bea18f668ab67f70699cc283a441ef398497b49b4d5272906cdd183","30bc829f724656e9988d3d085e3206fb903ee305ea8bae4484386c426fcb8c20","014c024bfc58b3d9fb5cd069f527233e56abf6ed724371e6644bcfd04f81317f","6379d446fe06e3cae3ff2f13fa3176301238e30953efa3eaf78b407d45973d79","6dbd343752f632f68450a5ff784f7fe70b1b34b803d64c5a806c8781f37d4452","22d281b5b806950e59ef23cda4b82a88c62f449108293157468daa484c5b9fd5","9e5be48a0cd05f59f304b431e3bfee0eb9f9900030541d041f73dd352172eaea","ce6a2c8473bc593e7e798db7cca4cdde614619203fcd181824a86fe974487cfb","6aa329205c715d51067ab1c213bfb23cef51ebb87dfad71941961f22f397ac8b","1193f30973aee0e86812dccb6b684fc3cd29dfeae48ca60cabf7749b2fe51e27","35613c47412d19d0237869a705fa6c6cc4ecd80c806ef47f27d050ec009bba56","cc743471c1a5853f1d42943a5cbd6d11878b7772d1d2866dfafa8bedca65f147","c978652c59aa6f10ba490d4ca5e95b3158ff8ace28d0be88e569d2c8e501d5f5","211a77f3c6627b563019c29ad886d25fc69fbb953470cdf6b813276a161e9b33","90179a1d6c6a1979c718c57e3d55eac3d7e3781db39d8f0e550f929bfb90fa5e","7e0ca77629c16cf74db67ac92e988024461e5c475170918939d2932334031c99","d06fd90ecff8914422825d8a253371f660e0ad532a05111d9d423244f6c0f88a","0577648bc2116e65dcd2c67fc59aa3d080314b2e200c70fda5ff780e98ca14fc","495f250e95d387acb6853af2fec21712057b3697e3fac12783b895178ca523f9","b8843748dc3391c35dbd28e3fac91d4ecbd3195fa30f5b9168ff8cf6b4126feb","2e6219cdeeb85d3a3081e7a5d6b9de30d4ea7fe0cbf205ae3d90a20af3f8f1b0","90cf89bf6fc0234b5a2742cc1f9dbf7b8b3b5673c97b671c622bc07749716ef5","e5dbe0ef63fa5b064b1729dd2281beff3aeb9a57f6cd9a9c59b8d9ab21134e72","b174f3e591feac4512a3d6bfa3db87c25f5a67546ff75ebae8ae728de3421fe4","cea00dfc446b994aaf0b3691f05bb8911282fe4d373db22b83c7ef488d8fa7c4","bb4422c1b6f8aa60eae9f2f33c37285bcd5224b2717fa5d04c8fad7d54a558db","a9fc09ff3a319ad1131afa9b811c82c688a5c1197939e84563e6084cff20e67e","12bcd7b2e032fe6bf0d8e9032088a9b66905e6e7eca566cec7252e44c963e711","7f41d44a81513690f70d53105c71095c71d2008d5836f12bd5af1cef72607745","ab411a548b33c69b557fe9b2e196799982fac3a787e29ea6503b26a8a3dc278b","5ed5ad091839faa1c8a7f94dac7969119572396b7f3d7616c446f55c77b0fbcb","72378023a6a046074713a8b2e1e9861f630c0c83a9e8f6e02f535ed6c80f71cd","d2f161c6845c8456b25e8827440ae852b3810a51561467b36e28413661415923","675db81c8bcbc8431c11562b388f293b6d7862c536fded78319458215c501abc","d8e87fc9649fb35a8d8b0a5c80916c2571e87a469fa2a5c652828b2cab0db3fc","ea1e18584e88054af19a0ab8cefc91d777afaf92f235ec8f89d0e711c10cc0b5","bc4f24a7312bb95eaadd9127cb04ef0195de04b7f3790e35fcf559abd7529588","742383c9cb6010a4dec309966aba1bb62dc87cf4c3590a97ae52f8471cd2135d","2fe51ae8a5f0a0db4142977161d53621ef7ebda5ff8a02596d00e68f574df637","6d09b29d6ebcdd702632f253bbc6b5eb506945460827847b2d74d07c8dfc08fc","654ee695490c27ac7412daa461b905185f6f5556a2867634fea45e0f7dc5bb80","ad5ed4ddb1763a1080b3cb65ad7340c05ee895bc7aa6e47a9c935dfd885e264d","d855e0d70eb422a93bfbe0c2a9659d031df5a80f86fa41d8c3f7a9d1a8929c41","a58c0eaf2c09a2e5f938b4daf53da7539d789d01ef719472740efc64db965ea8","458ee44857d4d12b993c33e37ba6cf37a36d5ba17eef6718fe6aa8d7badff0a9","53ed8f079daf744899324dee286261b2341d67b4310f233e6bdcc5ff807d78fb","e4f624319c456df3d0f06da65d652af8a4c3c96659a8a3a5376ea2615449f2d8","bdc97fb08fc12dbf5d908515b32ec5ccbdea8e263cb3bb0fddd35cd475390f76","8a19c6793546813c079f36f5ad8c894e2be689b341a413b1de29538187285a33","2287caf97a5046c15e4fc1f3089352056be1aac2517c451401dd9a1ebb5a98d1","5d35c7828c376a8c60660a45a4de112da4f8edc3001680a84ded2dbbeb7e6cd6","0d88cda741ed8b03fdcc9f76a3f466267f6803aea4243fbd74b1561d7d1daea2","d9c5ef1ab9f6dddae881e3cf3bb4ee6ddceaa041852e4264ba2fee19e976f7c7","c520acd0ec56b3c419144de8c7969e75729dbd1b15b4e166038587bd1b5dd9ca","ba8f51b50c66b190c4fda3c882e0eca9b1ad402017b2b7c551f3a5160a05d963"]);
const writes=[];
for(const file of ['CameraManager.cpp','PlayerController.cpp','UnitController.cpp','Character.cpp','SpawnManager.cpp','VehicleSpawn.cpp','pcSpawnDisplay.cpp','UiSystem.cpp','PlayerProfile.cpp','ToolTips.cpp','pcMain.cpp']){
  const relative=file==='pcSpawnDisplay.cpp'?'src/Battlefront2/Platform/Pc/'+file:dir+file;
  const path=join(cwd,relative);
  const original=normalize(git('show','HEAD:'+relative));
  const current=readFileSync(path,'latin1');
  const source=file==='pcMain.cpp'
    ? original.replace('    case WM_SYSCOMMAND:', `$&
        // DirectInput handles dodge. Windows' Alt menu loop otherwise suspends the game.
        if ((wParam & 0xfff0) == SC_KEYMENU && (lParam == 0 || lParam == VK_SPACE))
            return 0;
`)
    : file==='PlayerProfile.cpp'
    ? original.replace('    mOff = false;\n    memset(mToolTipCount,', '    mOff = true;\n    memset(mToolTipCount,')
    : file==='ToolTips.cpp'
    ? original.replace('#include "ToolTips.h"', '$&\nnamespace Commander { bool InCommanderView(); }')
      .replace('    ActivateThread(0, PER_FRAME);', `    else mAlwaysOff = true;
#ifdef BF2_COMMANDER_SMOKE
    LOG(LogRender, Inform, "Tooltip defaults: profile=%d off=%d on=%d", pProfile!=nullptr, mAlwaysOff, mAlwaysOn);
#endif
$&`)
      .replace('    TipType* pActive = 0;', `    // Keep saved Auto preferences for soldier view. Explicit On still wins.
    if (!mAlwaysOn && Commander::InCommanderView())
    {
        for (auto& tip : mTips)
            if (tip.mState == TipType::STATE_Active)
                tip.CancelTip(false);
        return true;
    }

$&`)
    : file==='UiSystem.cpp'
    ? original.replace('    GuiManager* pGui = GuiManager::Instance();\n    if (!pGui)', '    if (strcmp(kDoc.acTable, "bf2_commander") == 0) return GameState::GetState() == kMissionState;\n$&')
      .replace('if (bVisible && !bPopupPass)', 'if (bVisible && !bPopupPass && strcmp(kDoc.acTable, "bf2_commander") != 0)')
      .replace('void BeginFrame()','#include "CommanderUi.inl"\n\n$&')
      .replace('void FeedMouse()\n{','$&\n    for (const auto& doc : saDocuments)\n        if (doc.bShown && strcmp(doc.acTable,"bf2_commander")==0) return;')
    : file==='CameraManager.cpp'
    ? original.replace('// GLOBAL: SWBF2 0x007b27e0','#include "CommanderCamera.inl"\n\n$&')
      .replace('CameraManager::~CameraManager()\n{','$&\n    Commander::Reset();')
      .replace('        mCurGameCamera[mUpdatedCameraId]->SetupIconVisibility(mUpdatedCameraId);',
        '$&\n        if (mUpdatedCameraId == 0)\n            Commander::Update(mRedCamera[0], fDeltaTime, IsChaseMode(0), bScope);')
    : file==='pcSpawnDisplay.cpp'
    ? original.replace('bool SpawnDisplay::Update(float fDeltaTime)\n{','namespace Commander { bool Detached(); }\n\n$&\n    if (Commander::Detached()) return true;')
    : file==='SpawnManager.cpp'
    ? original.replace('int SpawnManager::GetTotalCharacterCount()', 'namespace Commander { void VehiclePools(); int Capacity(int); void StartRoster(); void Deploy(); }\n\n$&')
      .replace('void SpawnManager::SetupSoldierMemoryPool()\n{','$&\n    Commander::VehiclePools();')
      .replace('    return iCount;\n}\n\n// FUNCTION: SWBF2 0x0064e4c0','    return Commander::Capacity(iCount);\n}\n\n// FUNCTION: SWBF2 0x0064e4c0')
      .replace('\n}\n\n// FUNCTION: SWBF2 0x0064ea40','\n    Commander::StartRoster();$&')
      .replace('bool SpawnManager::Update(float fDeltaTime)\n{','$&\n    Commander::Deploy();')
    : file==='Character.cpp'
    ? original.replace('void Character::InitialUpdate()\n{','namespace Commander { bool Extra(Character*); int ActiveExtras(int); }\n\n$&\n    if (Commander::Extra(this)) { ActivateThread(0, PER_LOCAL_TURN); return; }')
      .replace('bool Character::Update(float fDeltaTime)\n{','$&\n    if (!mUnit && Commander::Extra(this)) return true;')
      .replace('mTeamPtr->mCurReinforcements <= mTeamPtr->GetMemberActive()', '$& - Commander::ActiveExtras(mTeamNumber)')
      .replace('Character* pMember = pTeam->GetMemberPtr(i);\n        if (pMember)', 'Character* pMember = pTeam->GetMemberPtr(i);\n        if (pMember && !Commander::Extra(pMember))')
    : file==='VehicleSpawn.cpp' ? original // Restore the native pad implementation on upgrade.
    : file==='UnitController.cpp'
    ? original.replace('void UnitController::UpdateHighLevel()', 'namespace Commander { bool Move(UnitController* bot); void Attack(UnitController*); }\n\n$&')
      .replace('    mLowLevelUpdateSkipDt = dt + mLowLevelUpdateSkipDt;', '    Commander::Move(this);\n    mLowLevelUpdateSkipDt = dt + mLowLevelUpdateSkipDt;')
      .replace('    CommandFsm::FSMUpdate(dt, false);','    if (!Commander::Move(this)) CommandFsm::FSMUpdate(dt, false);\n    else Commander::Attack(this);')
    : original.replace('void PlayerController::Update(float dt)','namespace Commander { bool Blocks(const Controllable* owner); }\n\n$&')
      .replace('if (((1 << iJoystick) & PlayerController::sEnabled) == 0)',
        'if (((1 << iJoystick) & PlayerController::sEnabled) == 0 || Commander::Blocks(mOwner))');
  if(normalize(current)===source)continue;
  const legacy={"UiSystem.cpp":"8b2e630f6a65a3ed663d019207df11a00148d17e5094b8f0757476ecd03773d8","UnitController.cpp":"8d7253122e807d1df1c3e13823b02ded2d5bf7155c92c7009288d6c03baf020f","SpawnManager.cpp":"4826d262de73ed179e855bd0b9b06f17c28da1caff62ae542197ce7ff8f0331b","VehicleSpawn.cpp":"381349a5cb05b2737c273d37d71254d3d8b5e0c27f33b1174782b190279b845f"};
  const upgrade=legacy[file]===createHash('sha256').update(normalize(current),'latin1').digest('hex') || file==='Character.cpp' && createHash('sha256').update(normalize(current),'latin1').digest('hex')==='76e636b1f3e86b6fe22a9f97be678f0026d5d53a342de85fc5f7d71fd72da3f2';
  if(!upgrade && normalize(current)!==original)throw Error('Unexpected local changes in '+path);
  const raw=upgrade?original:current;
  const lines=raw.split('\n');
  let i=0;
  const updated=source.split('\n').map(line=>{
    if(i<lines.length && lines[i].replace(/\r$/,'')===line)return lines[i++];
    if(line==='    mOff = true;'||line.includes('if (bVisible && !bPopupPass &&')||line.includes('Commander::Capacity(')||line.includes('Commander::ActiveExtras(')||line.includes('!Commander::Extra(pMember)')||line.includes('Commander::Blocks(mOwner)')||line.includes('!Commander::Move(this)'))i++;
    return line+(lines[i]?.endsWith('\r')?'\r':'');
  }).join('\n');
  if(normalize(updated)!==source)throw Error('Integration failed '+file);
  writes.push([path,updated]);
}
for(const file of ['CommanderCamera.inl','CommanderRig.h','CommanderSelection.h','CommanderOrders.inl','CommanderSupply.h','CommanderSupply.inl','CommanderPanel.inl','CommanderUi.inl']){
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

const ui=join(cwd,'bin/Win64/Release/data/ui');
mkdirSync(ui,{recursive:true});
for(const name of ['commander.rml','commander.rcss'])
  writeFileSync(join(ui,name),readFileSync(join(root,'ui',name)));
