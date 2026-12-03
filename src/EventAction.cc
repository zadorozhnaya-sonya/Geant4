#include "EventAction.hh"
#include "RunAction.hh"

#include "G4AnalysisManager.hh"
#include "G4Event.hh"
#include "G4PrimaryVertex.hh"
#include "G4PrimaryParticle.hh"
#include "G4LogicalVolume.hh"
#include "G4RunManager.hh"
#include "G4Run.hh"
#include "G4SystemOfUnits.hh"

EventAction::EventAction(RunAction* runAction) : fRunAction(runAction) {}

void EventAction::BeginOfEventAction(const G4Event*)
{
  fPe.fill(0);
  fEdepTarget = fEdepOuter = fEdepOther = 0.;
  fNScint = fNCer = 0;
}

void EventAction::AddEdep(const G4LogicalVolume* lv, G4double edep)
{
  // сравнение по имени: указатели на объёмы меняются при перестройке геометрии (/det/pmt/...)
  const auto& name = lv->GetName();
  if (name == "TargetLS")
    fEdepTarget += edep;
  else if (name == "OuterLS")
    fEdepOuter += edep;
  else
    fEdepOther += edep;
}

void EventAction::EndOfEventAction(const G4Event* event)
{
  auto det = static_cast<const DetectorConstruction*>(
    G4RunManager::GetRunManager()->GetUserDetectorConstruction());
  const G4int nPMT = det->GetNumberOfPMTs();

  G4int npe = 0;
  for (auto v : fPe) npe += v;

  G4ThreeVector pos;
  G4double e0 = 0.;
  if (auto vtx = event->GetPrimaryVertex(0)) {
    pos = vtx->GetPosition();
    if (auto p = vtx->GetPrimary(0)) e0 = p->GetKineticEnergy();
  }

  auto man = G4AnalysisManager::Instance();
  G4int c = 0;
  man->FillNtupleIColumn(c++, event->GetEventID());
  man->FillNtupleDColumn(c++, pos.x() / mm);
  man->FillNtupleDColumn(c++, pos.y() / mm);
  man->FillNtupleDColumn(c++, pos.z() / mm);
  man->FillNtupleDColumn(c++, e0 / MeV);
  man->FillNtupleDColumn(c++, fEdepTarget / MeV);
  man->FillNtupleDColumn(c++, fEdepOuter / MeV);
  man->FillNtupleDColumn(c++, fEdepOther / MeV);
  man->FillNtupleIColumn(c++, fNScint);
  man->FillNtupleIColumn(c++, fNCer);
  man->FillNtupleIColumn(c++, nPMT);
  man->FillNtupleIColumn(c++, npe);
  for (G4int i = 0; i < kMaxPMT; ++i) man->FillNtupleIColumn(c++, fPe[i]);
  man->AddNtupleRow();

  fRunAction->AddEvent(npe);

  // В интерактивных ранах (мало событий) печатаем подробности
  const auto run = G4RunManager::GetRunManager()->GetCurrentRun();
  if (run && run->GetNumberOfEventToBeProcessed() <= 20) {
    G4cout << "Событие " << event->GetEventID() << ": вершина (" << pos.x() / mm << ", "
           << pos.y() / mm << ", " << pos.z() / mm << ") мм, Edep мишень/внешн./прочее = "
           << fEdepTarget / MeV << " / " << fEdepOuter / MeV << " / " << fEdepOther / MeV
           << " МэВ\n   фотонов: сцинт. " << fNScint << ", черенк. " << fNCer
           << "   Npe = " << npe << "  [";
    for (G4int i = 0; i < nPMT; ++i) G4cout << fPe[i] << (i + 1 < nPMT ? " " : "");
    G4cout << "]" << G4endl;
  }
}
