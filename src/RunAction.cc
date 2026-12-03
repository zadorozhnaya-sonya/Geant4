#include "RunAction.hh"
#include "DetectorConstruction.hh"

#include "G4AnalysisManager.hh"
#include "G4AccumulableManager.hh"
#include "G4Run.hh"
#include "G4RunManager.hh"

#include <cmath>
#include <string>

RunAction::RunAction()
{
  G4AccumulableManager::Instance()->Register(fN);
  G4AccumulableManager::Instance()->Register(fSum);
  G4AccumulableManager::Instance()->Register(fSum2);

  auto man = G4AnalysisManager::Instance();
  man->SetDefaultFileType("root");
  man->SetFileName("spectrometer");
  man->SetNtupleMerging(true);     // один файл при многопоточном счёте
  man->SetVerboseLevel(0);

  // Одна строка = одно событие
  man->CreateNtuple("events", "Npe per event");
  man->CreateNtupleIColumn("event");
  man->CreateNtupleDColumn("x0");        // точка рождения первичной частицы, мм
  man->CreateNtupleDColumn("y0");
  man->CreateNtupleDColumn("z0");
  man->CreateNtupleDColumn("E0");        // кинетическая энергия первичной частицы, МэВ
  man->CreateNtupleDColumn("EdepTarget");  // энерговыделение в мишени, МэВ
  man->CreateNtupleDColumn("EdepOuter");   // во внешнем слое, МэВ
  man->CreateNtupleDColumn("EdepOther");   // в акриле, стекле ФЭУ, стали, МэВ
  man->CreateNtupleIColumn("nScint");      // число рождённых сцинтилляционных фотонов
  man->CreateNtupleIColumn("nCer");        // число черенковских фотонов
  man->CreateNtupleIColumn("nPMT");        // число ФЭУ в геометрии
  man->CreateNtupleIColumn("Npe");         // сумма фотоэлектронов по всем ФЭУ
  for (G4int i = 0; i < kMaxPMT; ++i)      // фотоэлектроны по каждому ФЭУ
    man->CreateNtupleIColumn("pe" + std::to_string(i));
  man->FinishNtuple();
}

void RunAction::BeginOfRunAction(const G4Run*)
{
  G4AccumulableManager::Instance()->Reset();
  G4AnalysisManager::Instance()->OpenFile();
}

void RunAction::EndOfRunAction(const G4Run* run)
{
  auto man = G4AnalysisManager::Instance();
  man->Write();
  man->CloseFile();

  G4AccumulableManager::Instance()->Merge();
  if (!IsMaster() || run->GetNumberOfEvent() == 0) return;

  const G4double n = fN.GetValue();
  const G4double mean = fSum.GetValue() / n;
  const G4double var = fSum2.GetValue() / n - mean * mean;
  const G4double rms = var > 0 ? std::sqrt(var) : 0.;

  G4cout << "\n------------- Итог рана " << run->GetRunID() << " -------------\n"
         << " Событий:                " << run->GetNumberOfEvent() << "\n"
         << " <Npe> (сумма по ФЭУ):   " << mean << "\n"
         << " RMS(Npe):               " << rms << "\n"
         << " RMS/<Npe>:              " << (mean > 0 ? 100. * rms / mean : 0.) << " %\n"
         << " Файл:                   " << man->GetFileName() << "\n"
         << "------------------------------------------------\n" << G4endl;
}
