#include "DetectorMessenger.hh"
#include "DetectorConstruction.hh"

#include "G4UIdirectory.hh"
#include "G4UIcmdWithAnInteger.hh"
#include "G4UIcmdWithADouble.hh"
#include "G4UIcmdWithADoubleAndUnit.hh"

DetectorMessenger::DetectorMessenger(DetectorConstruction* det) : fDet(det)
{
  fDetDir = new G4UIdirectory("/det/");
  fDetDir->SetGuidance("Параметры спектрометра");

  fPMTDir = new G4UIdirectory("/det/pmt/");
  fPMTDir->SetGuidance("Расстановка ФЭУ");

  fNPerSideCmd = new G4UIcmdWithAnInteger("/det/pmt/nPerSide", this);
  fNPerSideCmd->SetGuidance("Число ФЭУ на каждом торце (всего ФЭУ = 2 x n)");
  fNPerSideCmd->SetParameterName("n", false);
  fNPerSideCmd->SetRange("n>=1 && n<=8");
  fNPerSideCmd->AvailableForStates(G4State_PreInit, G4State_Idle);
  fNPerSideCmd->SetToBeBroadcasted(false);

  fRingRCmd = new G4UIcmdWithADoubleAndUnit("/det/pmt/ringRadius", this);
  fRingRCmd->SetGuidance("Радиус окружности, на которой стоят центры ФЭУ");
  fRingRCmd->SetParameterName("R", false);
  fRingRCmd->SetUnitCategory("Length");
  fRingRCmd->SetDefaultUnit("mm");
  fRingRCmd->AvailableForStates(G4State_PreInit, G4State_Idle);
  fRingRCmd->SetToBeBroadcasted(false);

  fPhi0Cmd = new G4UIcmdWithADoubleAndUnit("/det/pmt/phiOffset", this);
  fPhi0Cmd->SetGuidance("Азимут первого ФЭУ");
  fPhi0Cmd->SetParameterName("phi0", false);
  fPhi0Cmd->SetUnitCategory("Angle");
  fPhi0Cmd->SetDefaultUnit("deg");
  fPhi0Cmd->AvailableForStates(G4State_PreInit, G4State_Idle);
  fPhi0Cmd->SetToBeBroadcasted(false);

  fMylarRCmd = new G4UIcmdWithADouble("/det/mylarReflectivity", this);
  fMylarRCmd->SetGuidance("Коэффициент отражения майлара (0..1)");
  fMylarRCmd->SetParameterName("R", false);
  fMylarRCmd->SetRange("R>=0 && R<=1");
  fMylarRCmd->AvailableForStates(G4State_PreInit, G4State_Idle);
  fMylarRCmd->SetToBeBroadcasted(false);

  fYieldScaleCmd = new G4UIcmdWithADouble("/det/lightYieldScale", this);
  fYieldScaleCmd->SetGuidance("Множитель световыхода. ТОЛЬКО для визуализации; для расчётов = 1");
  fYieldScaleCmd->SetParameterName("s", false);
  fYieldScaleCmd->SetRange("s>0 && s<=1");
  fYieldScaleCmd->AvailableForStates(G4State_PreInit, G4State_Idle);
  fYieldScaleCmd->SetToBeBroadcasted(false);
}

DetectorMessenger::~DetectorMessenger()
{
  delete fNPerSideCmd;
  delete fRingRCmd;
  delete fPhi0Cmd;
  delete fMylarRCmd;
  delete fYieldScaleCmd;
  delete fPMTDir;
  delete fDetDir;
}

void DetectorMessenger::SetNewValue(G4UIcommand* cmd, G4String value)
{
  if (cmd == fNPerSideCmd)
    fDet->SetPMTsPerSide(fNPerSideCmd->GetNewIntValue(value));
  else if (cmd == fRingRCmd)
    fDet->SetPMTRingRadius(fRingRCmd->GetNewDoubleValue(value));
  else if (cmd == fPhi0Cmd)
    fDet->SetPMTPhiOffset(fPhi0Cmd->GetNewDoubleValue(value));
  else if (cmd == fMylarRCmd)
    fDet->SetMylarReflectivity(fMylarRCmd->GetNewDoubleValue(value));
  else if (cmd == fYieldScaleCmd)
    fDet->SetLightYieldScale(fYieldScaleCmd->GetNewDoubleValue(value));
}
