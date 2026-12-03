#ifndef DetectorConstruction_h
#define DetectorConstruction_h 1

#include "G4VUserDetectorConstruction.hh"
#include "globals.hh"
#include "G4SystemOfUnits.hh"

class G4Material;
class G4MaterialPropertiesTable;
class G4OpticalSurface;
class G4LogicalVolume;
class G4VPhysicalVolume;
class DetectorMessenger;

// Максимальное число ФЭУ (по ТЗ от 8 до 16) — столько колонок в ntuple
constexpr G4int kMaxPMT = 16;

class DetectorConstruction : public G4VUserDetectorConstruction
{
public:
  DetectorConstruction();
  ~DetectorConstruction() override;

  G4VPhysicalVolume* Construct() override;

  // --- параметры, меняемые из макросов (/det/...) ---
  void SetPMTsPerSide(G4int n);
  void SetPMTRingRadius(G4double r);
  void SetPMTPhiOffset(G4double phi);
  void SetMylarReflectivity(G4double r);
  void SetLightYieldScale(G4double s);   // только для визуализации!

  G4int GetNumberOfPMTs() const { return 2 * fPMTsPerSide; }
  void Print() const;

private:
  void DefineMaterials();                // Materials.cc
  void DefineSurfaces();                 // Materials.cc
  G4VPhysicalVolume* BuildGeometry();
  G4bool PMTsOverlap() const;

  DetectorMessenger* fMessenger = nullptr;

  // Материалы
  G4Material* fAir = nullptr;
  G4Material* fSteel = nullptr;
  G4Material* fAcrylic = nullptr;
  G4Material* fLS = nullptr;       // ЛАБ + PPO + bis-MSB (внешний слой)
  G4Material* fGdLS = nullptr;     // ЛАБ + PPO + bis-MSB + Gd 0.5 г/л (мишень)
  G4Material* fGlass = nullptr;    // боросиликатное стекло колбы ФЭУ
  G4Material* fBialkali = nullptr; // фотокатод

  G4MaterialPropertiesTable* fLSmpt = nullptr;
  G4MaterialPropertiesTable* fGdLSmpt = nullptr;
  G4double fLSYield = 0.;
  G4double fGdLSYield = 0.;

  // Оптические поверхности
  G4OpticalSurface* fMylarSurface = nullptr;
  G4OpticalSurface* fCathodeSurface = nullptr;

  // --- геометрия ---
  // Сосуд внешнего слоя: Ø1000, высота жидкости 1000, стенка 5, плиты 25
  G4double fTankR = 500.*mm;
  G4double fTankWall = 5.*mm;
  G4double fLSHalfZ = 500.*mm;
  G4double fPlateT = 25.*mm;
  // Мишень: снаружи Ø800 x 530, внутри Ø780 x 510 (акрил 10 мм)
  G4double fTargetR = 390.*mm;
  G4double fTargetHalfZ = 255.*mm;
  G4double fAcrylicT = 10.*mm;
  // ФЭУ-49: колба Ø202 мм -> полусфера R = 85 мм, стекло 3 мм
  G4double fPMTR = 85.*mm;
  G4double fPMTGlassT = 3.*mm;
  G4double fCathodeT = 0.05*mm;
  G4int fPMTsPerSide = 4;
  G4double fPMTRingR = 390.7 / 2. * mm;   // по эскизу: между центрами ФЭУ 390.7 мм
  G4double fPMTPhi0 = 0.;
  G4double fMylarR = 0.95;
};

#endif
