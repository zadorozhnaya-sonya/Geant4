#include "DetectorConstruction.hh"
#include "DetectorMessenger.hh"

#include "G4Material.hh"
#include "G4MaterialPropertiesTable.hh"
#include "G4OpticalSurface.hh"
#include "G4LogicalBorderSurface.hh"
#include "G4LogicalSkinSurface.hh"

#include "G4Box.hh"
#include "G4Tubs.hh"
#include "G4Sphere.hh"
#include "G4LogicalVolume.hh"
#include "G4PVPlacement.hh"
#include "G4RotationMatrix.hh"
#include "G4ThreeVector.hh"

#include "G4VisAttributes.hh"
#include "G4Colour.hh"
#include "G4RunManager.hh"
#include "G4PhysicalConstants.hh"
#include "G4SystemOfUnits.hh"
#include "G4UnitsTable.hh"

#include <cmath>

DetectorConstruction::DetectorConstruction()
{
  DefineMaterials();
  DefineSurfaces();
  fMessenger = new DetectorMessenger(this);
}

DetectorConstruction::~DetectorConstruction()
{
  delete fMessenger;
}

G4VPhysicalVolume* DetectorConstruction::Construct()
{
  return BuildGeometry();
}

// ---------------------------------------------------------------------------
// Иерархия объёмов:
//   World (воздух)
//    └ Tank (сталь: боковая стенка + верхняя/нижняя плиты)
//       └ OuterLS (ЛАБ+PPO+bis-MSB)
//          ├ TargetRing   (акрил, боковая стенка мишени; на внешней стороне — майлар)
//          ├ TargetLidTop / TargetLidBot (акрил, прозрачные крышки)
//          ├ TargetLS     (ЛАБ+PPO+bis-MSB+Gd)
//          └ PMT x N      (стеклянная полусфера)
//              └ Cathode  (тонкий слой фотокатода под стеклом)
// Сосуд мишени разрезан на кольцо и крышки, чтобы майлар (G4LogicalBorderSurface)
// был только на боковой поверхности, а торцы пропускали свет к ФЭУ.
// ---------------------------------------------------------------------------
G4VPhysicalVolume* DetectorConstruction::BuildGeometry()
{
  const G4bool check = true;   // проверка перекрытий при размещении

  if (PMTsOverlap()) {
    G4Exception("DetectorConstruction::BuildGeometry", "Det001", JustWarning,
                "Соседние ФЭУ в кольце перекрываются: увеличьте /det/pmt/ringRadius");
  }

  // --- World ---
  const G4double tankHalfZ = fLSHalfZ + fPlateT;
  auto solidWorld = new G4Box("World", fTankR + 20 * cm, fTankR + 20 * cm, tankHalfZ + 20 * cm);
  auto logicWorld = new G4LogicalVolume(solidWorld, fAir, "World");
  auto physWorld = new G4PVPlacement(nullptr, G4ThreeVector(), logicWorld, "World", nullptr, false, 0, check);

  // --- стальной сосуд внешнего слоя (сплошной цилиндр, внутрь вложен ЛАБ) ---
  auto solidTank = new G4Tubs("Tank", 0., fTankR, tankHalfZ, 0., twopi);
  auto logicTank = new G4LogicalVolume(solidTank, fSteel, "Tank");
  new G4PVPlacement(nullptr, G4ThreeVector(), logicTank, "Tank", logicWorld, false, 0, check);

  // --- внешний сцинтиллятор ---
  auto solidOuter = new G4Tubs("OuterLS", 0., fTankR - fTankWall, fLSHalfZ, 0., twopi);
  auto logicOuter = new G4LogicalVolume(solidOuter, fLS, "OuterLS");
  auto physOuter = new G4PVPlacement(nullptr, G4ThreeVector(), logicOuter, "OuterLS", logicTank, false, 0, check);

  // --- сосуд мишени: кольцо + две крышки ---
  const G4double vesselR = fTargetR + fAcrylicT;
  auto solidRing = new G4Tubs("TargetRing", fTargetR, vesselR, fTargetHalfZ, 0., twopi);
  auto logicRing = new G4LogicalVolume(solidRing, fAcrylic, "TargetRing");
  auto physRing = new G4PVPlacement(nullptr, G4ThreeVector(), logicRing, "TargetRing", logicOuter, false, 0, check);

  auto solidLid = new G4Tubs("TargetLid", 0., vesselR, fAcrylicT / 2., 0., twopi);
  auto logicLid = new G4LogicalVolume(solidLid, fAcrylic, "TargetLid");
  const G4double zLid = fTargetHalfZ + fAcrylicT / 2.;
  new G4PVPlacement(nullptr, G4ThreeVector(0, 0, +zLid), logicLid, "TargetLidTop", logicOuter, false, 0, check);
  new G4PVPlacement(nullptr, G4ThreeVector(0, 0, -zLid), logicLid, "TargetLidBot", logicOuter, false, 1, check);

  // --- мишень ---
  auto solidTarget = new G4Tubs("TargetLS", 0., fTargetR, fTargetHalfZ, 0., twopi);
  auto logicTarget = new G4LogicalVolume(solidTarget, fGdLS, "TargetLS");
  new G4PVPlacement(nullptr, G4ThreeVector(), logicTarget, "TargetLS", logicOuter, false, 0, check);

  // --- майлар на внешней боковой поверхности мишени (в обе стороны) ---
  new G4LogicalBorderSurface("MylarIn", physRing, physOuter, fMylarSurface);
  new G4LogicalBorderSurface("MylarOut", physOuter, physRing, fMylarSurface);

  // --- ФЭУ: полусфера колбы ФЭУ-49Б, купол смотрит на мишень ---
  auto solidPMT = new G4Sphere("PMT", 0., fPMTR, 0., twopi, 0., halfpi);
  auto logicPMT = new G4LogicalVolume(solidPMT, fGlass, "PMT");

  const G4double rCath = fPMTR - fPMTGlassT;
  auto solidCath = new G4Sphere("Cathode", rCath - fCathodeT, rCath, 0., twopi, 0., halfpi);
  auto logicCath = new G4LogicalVolume(solidCath, fBialkali, "Cathode");
  new G4PVPlacement(nullptr, G4ThreeVector(), logicCath, "Cathode", logicPMT, false, 0, check);
  new G4LogicalSkinSurface("CathodeSurface", logicCath, fCathodeSurface);

  // Экватор колбы — на 0.1 мм ниже поверхности плиты (чтобы не было касания с границей OuterLS)
  const G4double zPMT = fLSHalfZ - 0.1 * mm;
  auto flip = new G4RotationMatrix();
  flip->rotateX(180. * deg);

  G4int copy = 0;
  for (G4int side = 0; side < 2; ++side) {         // 0 — верхние, 1 — нижние
    
    // --- НОВОЕ: Центральный ФЭУ (только для нечетного числа) ---
    if (fPMTsPerSide % 2 != 0) {
      const G4ThreeVector posCenter(0., 0., side == 0 ? +zPMT : -zPMT);
      new G4PVPlacement(side == 0 ? flip : nullptr, posCenter, logicPMT, "PMT", logicOuter, false, copy, check);
      ++copy;
    }

    // --- Кольцо ФЭУ ---
    // Если число нечетное, один ФЭУ уже ушел в центр, оставляем остальные на кольцо.
    // Если четное — все идут на кольцо.
    G4int nRing = (fPMTsPerSide % 2 != 0) ? (fPMTsPerSide - 1) : fPMTsPerSide;
    
    for (G4int i = 0; i < nRing; ++i) {
      const G4double phi = fPMTPhi0 + i * twopi / nRing;
      const G4ThreeVector pos(fPMTRingR * std::cos(phi), fPMTRingR * std::sin(phi),
                              side == 0 ? +zPMT : -zPMT);
      new G4PVPlacement(side == 0 ? flip : nullptr, pos, logicPMT, "PMT", logicOuter, false, copy, check);
      ++copy;
    }
  }

  // --- атрибуты визуализации ---
  logicWorld->SetVisAttributes(G4VisAttributes::GetInvisible());
  auto vaTank = new G4VisAttributes(G4Colour(0.6, 0.6, 0.6, 0.15));
  vaTank->SetForceWireframe(true);
  logicTank->SetVisAttributes(vaTank);
  auto vaOuter = new G4VisAttributes(G4Colour(0.4, 0.7, 1.0, 0.08));
  vaOuter->SetForceWireframe(true);
  logicOuter->SetVisAttributes(vaOuter);
  logicRing->SetVisAttributes(new G4VisAttributes(G4Colour(0.85, 0.85, 0.9, 0.35)));  // майлар
  logicLid->SetVisAttributes(new G4VisAttributes(G4Colour(0.9, 0.9, 1.0, 0.15)));
  logicTarget->SetVisAttributes(new G4VisAttributes(G4Colour(0.2, 0.5, 1.0, 0.2)));
  logicPMT->SetVisAttributes(new G4VisAttributes(G4Colour(1.0, 0.6, 0.1, 0.5)));
  logicCath->SetVisAttributes(new G4VisAttributes(G4Colour(0.8, 0.3, 0.0, 0.8)));

  Print();
  return physWorld;
}

// Проверка, что соседние ФЭУ в кольце не пересекаются и не выходят за стенку
G4bool DetectorConstruction::PMTsOverlap() const
{
  if (fPMTRingR + fPMTR > fTankR - fTankWall) return true;
  if (fPMTsPerSide < 2) return false;
  
  // Учитываем, что при нечетном числе ФЭУ на кольце их на 1 меньше
  G4int nRing = (fPMTsPerSide % 2 != 0) ? (fPMTsPerSide - 1) : fPMTsPerSide;
  if (nRing < 2) return false; // Если на кольце 1 или 0, перекрытия быть не может

  const G4double chord = 2. * fPMTRingR * std::sin(pi / nRing);
  return chord < 2. * fPMTR;
}

void DetectorConstruction::Print() const
{
  G4int nRing = (fPMTsPerSide % 2 != 0) ? (fPMTsPerSide - 1) : fPMTsPerSide;
  G4String configStr = (fPMTsPerSide % 2 != 0) ? "1 в центре + " : "";
  
  G4cout << "\n========== Детектор ==========\n"
         << " Внешний ЛАБ:   R = " << G4BestUnit(fTankR - fTankWall, "Length")
         << ", H = " << G4BestUnit(2 * fLSHalfZ, "Length") << "\n"
         << " Мишень (Gd):   R = " << G4BestUnit(fTargetR, "Length")
         << ", H = " << G4BestUnit(2 * fTargetHalfZ, "Length")
         << ", акрил " << G4BestUnit(fAcrylicT, "Length") << "\n"
         << " Майлар:        R = " << fMylarR << " (зеркальный)\n"
         << " ФЭУ (на торец):" << configStr << nRing << " по кольцу, кольцо R = "
         << G4BestUnit(fPMTRingR, "Length") << ", phi0 = " << fPMTPhi0 / deg << " deg\n"
         << " Всего ФЭУ:     " << 2 * fPMTsPerSide << " шт.\n"
         << "==============================\n" << G4endl;
}

// ---------------------------------------------------------------------------
// Сеттеры для мессенджера
// ---------------------------------------------------------------------------
void DetectorConstruction::SetPMTsPerSide(G4int n)
{
  if (n < 1 || 2 * n > kMaxPMT) {
    G4cerr << "Число ФЭУ на сторону должно быть от 1 до " << kMaxPMT / 2 << G4endl;
    return;
  }
  fPMTsPerSide = n;
  G4RunManager::GetRunManager()->ReinitializeGeometry();
}

void DetectorConstruction::SetPMTRingRadius(G4double r)
{
  fPMTRingR = r;
  G4RunManager::GetRunManager()->ReinitializeGeometry();
}

void DetectorConstruction::SetPMTPhiOffset(G4double phi)
{
  fPMTPhi0 = phi;
  G4RunManager::GetRunManager()->ReinitializeGeometry();
}
