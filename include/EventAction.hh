#ifndef EventAction_h
#define EventAction_h 1

#include "G4UserEventAction.hh"
#include "DetectorConstruction.hh"
#include "globals.hh"

#include <array>

class RunAction;
class G4LogicalVolume;

// Накопление по событию: фотоэлектроны по каждому ФЭУ, энерговыделение,
// число рождённых оптических фотонов. В конце события — строка ntuple.
class EventAction : public G4UserEventAction
{
public:
  explicit EventAction(RunAction* runAction);
  ~EventAction() override = default;

  void BeginOfEventAction(const G4Event*) override;
  void EndOfEventAction(const G4Event*) override;

  void AddPe(G4int pmt)
  {
    if (pmt >= 0 && pmt < kMaxPMT) ++fPe[pmt];
  }
  void AddEdep(const G4LogicalVolume* lv, G4double edep);
  void AddScint() { ++fNScint; }
  void AddCerenkov() { ++fNCer; }

private:
  RunAction* fRunAction;

  std::array<G4int, kMaxPMT> fPe{};
  G4double fEdepTarget = 0.;
  G4double fEdepOuter = 0.;
  G4double fEdepOther = 0.;
  G4int fNScint = 0;
  G4int fNCer = 0;
};

#endif
