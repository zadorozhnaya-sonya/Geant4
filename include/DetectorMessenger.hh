#ifndef DetectorMessenger_h
#define DetectorMessenger_h 1

#include "G4UImessenger.hh"
#include "globals.hh"

class DetectorConstruction;
class G4UIdirectory;
class G4UIcmdWithAnInteger;
class G4UIcmdWithADouble;
class G4UIcmdWithADoubleAndUnit;

// Команды /det/... для изменения параметров детектора из макросов
class DetectorMessenger : public G4UImessenger
{
public:
  explicit DetectorMessenger(DetectorConstruction* det);
  ~DetectorMessenger() override;

  void SetNewValue(G4UIcommand* cmd, G4String value) override;

private:
  DetectorConstruction* fDet;

  G4UIdirectory* fDetDir;
  G4UIdirectory* fPMTDir;
  G4UIcmdWithAnInteger* fNPerSideCmd;
  G4UIcmdWithADoubleAndUnit* fRingRCmd;
  G4UIcmdWithADoubleAndUnit* fPhi0Cmd;
  G4UIcmdWithADouble* fMylarRCmd;
  G4UIcmdWithADouble* fYieldScaleCmd;
};

#endif
