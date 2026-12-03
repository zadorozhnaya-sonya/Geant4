// Спектрометр антинейтрино: ЛАБ-сцинтиллятор + Gd, ФЭУ Hamamatsu R5912
// Запуск:
//   ./spectrometer                 — интерактивный режим (Qt), выполняется vis.mac
//   ./spectrometer run1.mac [N]    — пакетный режим, N — число потоков

#include "DetectorConstruction.hh"
#include "ActionInitialization.hh"

#include "G4RunManagerFactory.hh"
#include "G4UImanager.hh"
#include "G4UIExecutive.hh"
#include "G4VisExecutive.hh"

#include "QGSP_BIC_HP.hh"
#include "G4EmStandardPhysics_option4.hh"
#include "G4OpticalPhysics.hh"
#include "G4OpticalParameters.hh"

#include <cstdlib>

int main(int argc, char** argv)
{
  G4UIExecutive* ui = nullptr;
  if (argc == 1) ui = new G4UIExecutive(argc, argv);

  auto runManager = G4RunManagerFactory::CreateRunManager(G4RunManagerType::Default);
  if (argc >= 3) runManager->SetNumberOfThreads(std::atoi(argv[2]));

  // Геометрия
  runManager->SetUserInitialization(new DetectorConstruction());

  // Физика: адронная часть с HP-нейтронами (понадобится для захвата n на Gd в п.3–5),
  // ЭМ-физика option4 (точная при низких энергиях), оптические процессы
  auto physicsList = new QGSP_BIC_HP;
  physicsList->ReplacePhysics(new G4EmStandardPhysics_option4());
  physicsList->RegisterPhysics(new G4OpticalPhysics());
  physicsList->SetVerboseLevel(0);

  // Параметры оптики (в Geant4 11 задаются здесь, а не у самих процессов)
  auto op = G4OpticalParameters::Instance();
  op->SetScintTrackSecondariesFirst(true);   // сначала трекаем фотоны, потом первичную частицу
  op->SetCerenkovTrackSecondariesFirst(true);
  op->SetCerenkovMaxPhotonsPerStep(100);
  op->SetCerenkovMaxBetaChange(10.0);
  op->SetScintByParticleType(false);         // световыход один для всех частиц, тушение — по Бирксу
  op->SetVerboseLevel(0);

  runManager->SetUserInitialization(physicsList);
  runManager->SetUserInitialization(new ActionInitialization());

  auto visManager = new G4VisExecutive("Quiet");
  visManager->Initialize();

  auto UImanager = G4UImanager::GetUIpointer();
  if (!ui) {
    UImanager->ApplyCommand(G4String("/control/execute ") + argv[1]);
  }
  else {
    UImanager->ApplyCommand("/control/execute vis.mac");
    ui->SessionStart();
    delete ui;
  }

  delete visManager;
  delete runManager;
  return 0;
}
