#include "SteppingAction.hh"
#include "EventAction.hh"

#include "G4Step.hh"
#include "G4Track.hh"
#include "G4OpticalPhoton.hh"
#include "G4OpBoundaryProcess.hh"
#include "G4EmProcessSubType.hh"   // fCerenkov, fScintillation
#include "G4ProcessManager.hh"
#include "G4VProcess.hh"
#include "G4LogicalVolume.hh"

SteppingAction::SteppingAction(EventAction* eventAction) : fEventAction(eventAction) {}

void SteppingAction::UserSteppingAction(const G4Step* step)
{
  const G4Track* track = step->GetTrack();

  // --- обычные частицы: энерговыделение по объёмам ---
  if (track->GetDefinition() != G4OpticalPhoton::Definition()) {
    const G4double edep = step->GetTotalEnergyDeposit();
    if (edep > 0.) {
      fEventAction->AddEdep(step->GetPreStepPoint()->GetTouchable()->GetVolume()->GetLogicalVolume(),
                            edep);
    }
    return;
  }

  // --- оптические фотоны ---
  // счётчик рождённых фотонов (на первом шаге трека)
  if (track->GetCurrentStepNumber() == 1 && track->GetCreatorProcess()) {
    const G4int type = track->GetCreatorProcess()->GetProcessSubType();
    if (type == fScintillation)
      fEventAction->AddScint();
    else if (type == fCerenkov)
      fEventAction->AddCerenkov();
  }

  const G4StepPoint* post = step->GetPostStepPoint();
  if (post->GetStepStatus() != fGeomBoundary) return;

  // Ищем процесс OpBoundary один раз (в каждом потоке свой экземпляр)
  if (!fBoundary) {
    auto pv = G4OpticalPhoton::Definition()->GetProcessManager()->GetProcessList();
    for (std::size_t i = 0; i < pv->size(); ++i) {
      if ((*pv)[i]->GetProcessName() == "OpBoundary") {
        fBoundary = static_cast<G4OpBoundaryProcess*>((*pv)[i]);
        break;
      }
    }
    if (!fBoundary) return;
  }

  if (fBoundary->GetStatus() == Detection) {
    // колба ФЭУ — мать фотокатода (глубина 1), её номер копии = номер ФЭУ
    fEventAction->AddPe(post->GetTouchable()->GetCopyNumber(1));
  }
}
