#include "PrimaryGeneratorAction.hh"

#include "G4GeneralParticleSource.hh"
#include "G4SingleParticleSource.hh"
#include "G4SPSAngDistribution.hh"
#include "G4SPSEneDistribution.hh"
#include "G4SPSPosDistribution.hh"
#include "G4Electron.hh"
#include "G4Event.hh"
#include "G4SystemOfUnits.hh"

PrimaryGeneratorAction::PrimaryGeneratorAction()
{
  fGPS = new G4GeneralParticleSource();

  // Значения по умолчанию: электрон 1 МэВ, изотропно, из центра детектора.
  // Всё переопределяется командами /gps/... в макросах.
  auto src = fGPS->GetCurrentSource();
  src->SetParticleDefinition(G4Electron::Definition());
  src->GetEneDist()->SetEnergyDisType("Mono");
  src->GetEneDist()->SetMonoEnergy(1. * MeV);
  src->GetAngDist()->SetAngDistType("iso");
  src->GetPosDist()->SetPosDisType("Point");
  src->GetPosDist()->SetCentreCoords(G4ThreeVector(0., 0., 0.));
}

PrimaryGeneratorAction::~PrimaryGeneratorAction()
{
  delete fGPS;
}

void PrimaryGeneratorAction::GeneratePrimaries(G4Event* event)
{
  fGPS->GeneratePrimaryVertex(event);
}
