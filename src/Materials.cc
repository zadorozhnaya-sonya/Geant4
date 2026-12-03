// Материалы и оптические свойства.
// Все спектральные таблицы заданы на одной сетке длин волн 300–650 нм.
// Значения — типовые литературные (Daya Bay / JUNO для ЛАБ, даташит Hamamatsu для R5912).

#include "DetectorConstruction.hh"

#include "G4NistManager.hh"
#include "G4Material.hh"
#include "G4Element.hh"
#include "G4MaterialPropertiesTable.hh"
#include "G4OpticalSurface.hh"
#include "G4PhysicalConstants.hh"
#include "G4SystemOfUnits.hh"

#include <cmath>
#include <vector>

namespace
{
// Длины волн, нм (по убыванию -> энергии фотонов по возрастанию, как требует Geant4)
const std::vector<G4double> kLambda = {650, 600, 550, 520, 500, 480, 460, 450, 440, 430,
                                       420, 410, 400, 390, 380, 370, 360, 340, 320, 300};

std::vector<G4double> PhotonEnergies()
{
  std::vector<G4double> e;
  for (auto l : kLambda) e.push_back(h_Planck * c_light / (l * nm));
  return e;
}

// Показатель преломления ЛАБ
const std::vector<G4double> kRindexLAB = {1.478, 1.480, 1.483, 1.485, 1.486, 1.488, 1.490,
                                          1.491, 1.492, 1.494, 1.495, 1.497, 1.499, 1.501,
                                          1.503, 1.506, 1.509, 1.516, 1.525, 1.536};

// Длина поглощения ЛАБ-сцинтиллятора, м (ниже ~390 нм — сильное поглощение PPO/bis-MSB;
// переизлучение не моделируется, т.к. сразу генерируется спектр bis-MSB)
const std::vector<G4double> kAbsLS_m = {20., 20., 20., 20., 20., 20., 18., 17., 16., 14.,
                                        12., 8., 4., 1.5, 0.5, 0.1, 0.02, 0.001, 0.001, 0.001};

// Спектр излучения bis-MSB (относительные единицы), максимум ~420–430 нм
const std::vector<G4double> kEmission = {0., 0., 0.02, 0.06, 0.12, 0.25, 0.45, 0.60, 0.85, 0.95,
                                         1.00, 0.75, 0.45, 0.15, 0.02, 0., 0., 0., 0., 0.};

// Акрил (оргстекло)
const std::vector<G4double> kAbsAcrylic_m = {5., 5., 5., 5., 5., 5., 5., 5., 5., 5.,
                                             5., 5., 5., 3., 2., 1., 0.5, 0.05, 0.01, 0.001};

// Квантовая эффективность бищелочного фотокатода R5912 (типовая кривая, пик ~25% при 390 нм)
const std::vector<G4double> kQE = {0.002, 0.008, 0.030, 0.060, 0.100, 0.150, 0.190, 0.210, 0.220, 0.225,
                                   0.230, 0.230, 0.225, 0.215, 0.200, 0.180, 0.150, 0.100, 0.050, 0.015};

std::vector<G4double> Scaled(const std::vector<G4double>& v, G4double unit)
{
  std::vector<G4double> r;
  for (auto x : v) r.push_back(x * unit);
  return r;
}

std::vector<G4double> Constant(G4double value)
{
  return std::vector<G4double>(kLambda.size(), value);
}

// Рэлеевское рассеяние в ЛАБ: ~28 м на 430 нм, масштаб lambda^4
std::vector<G4double> RayleighLAB()
{
  std::vector<G4double> r;
  for (auto l : kLambda) r.push_back(28. * m * std::pow(l / 430., 4));
  return r;
}

// Таблица свойств сцинтиллятора
G4MaterialPropertiesTable* MakeLSTable(G4double yield, G4double absScale)
{
  const auto E = PhotonEnergies();
  auto mpt = new G4MaterialPropertiesTable();
  mpt->AddProperty("RINDEX", E, kRindexLAB);
  mpt->AddProperty("ABSLENGTH", E, Scaled(kAbsLS_m, absScale * m));
  mpt->AddProperty("RAYLEIGH", E, RayleighLAB());
  mpt->AddProperty("SCINTILLATIONCOMPONENT1", E, kEmission);
  mpt->AddProperty("SCINTILLATIONCOMPONENT2", E, kEmission);
  mpt->AddConstProperty("SCINTILLATIONYIELD", yield);
  mpt->AddConstProperty("RESOLUTIONSCALE", 1.0);
  mpt->AddConstProperty("SCINTILLATIONTIMECONSTANT1", 5. * ns);
  mpt->AddConstProperty("SCINTILLATIONTIMECONSTANT2", 25. * ns);
  mpt->AddConstProperty("SCINTILLATIONYIELD1", 0.8);
  mpt->AddConstProperty("SCINTILLATIONYIELD2", 0.2);
  return mpt;
}
}  // namespace

// ---------------------------------------------------------------------------
void DetectorConstruction::DefineMaterials()
{
  auto nist = G4NistManager::Instance();
  auto H = nist->FindOrBuildElement("H");
  auto C = nist->FindOrBuildElement("C");
  auto N = nist->FindOrBuildElement("N");
  auto O = nist->FindOrBuildElement("O");
  auto Gd = nist->FindOrBuildElement("Gd");

  fAir = nist->FindOrBuildMaterial("G4_AIR");
  fSteel = nist->FindOrBuildMaterial("G4_STAINLESS-STEEL");

  // ЛАБ, усреднённая формула C18H30 (C6H5-C12H25)
  auto LAB = new G4Material("LAB", 0.86 * g / cm3, 2);
  LAB->AddElement(C, 18);
  LAB->AddElement(H, 30);

  // PPO (2,5-дифенилоксазол) C15H11NO
  auto PPO = new G4Material("PPO", 1.06 * g / cm3, 4);
  PPO->AddElement(C, 15);
  PPO->AddElement(H, 11);
  PPO->AddElement(N, 1);
  PPO->AddElement(O, 1);

  // bis-MSB C24H22
  auto bisMSB = new G4Material("bisMSB", 1.3 * g / cm3, 2);
  bisMSB->AddElement(C, 24);
  bisMSB->AddElement(H, 22);

  // Массовые доли добавок: концентрация [г/л] / плотность ЛАБ [г/л]
  const G4double rhoLAB = 860.;               // г/л
  const G4double wPPO = 3.0 / rhoLAB;         // 3 г/л
  const G4double wMSB = 0.015 / rhoLAB;       // 15 мг/л
  const G4double wGd = 0.5 / rhoLAB;          // 0.5 г/л

  // Внешний сцинтиллятор: ЛАБ + PPO + bis-MSB
  fLS = new G4Material("LS", 0.86 * g / cm3, 3);
  fLS->AddMaterial(LAB, 1. - wPPO - wMSB);
  fLS->AddMaterial(PPO, wPPO);
  fLS->AddMaterial(bisMSB, wMSB);

  // Мишень: ЛАБ + PPO + bis-MSB + Gd
  fGdLS = new G4Material("GdLS", 0.86 * g / cm3, 4);
  fGdLS->AddMaterial(LAB, 1. - wPPO - wMSB - wGd);
  fGdLS->AddMaterial(PPO, wPPO);
  fGdLS->AddMaterial(bisMSB, wMSB);
  fGdLS->AddElement(Gd, wGd);

  // Оргстекло (ПММА) C5H8O2
  fAcrylic = new G4Material("Acrylic", 1.19 * g / cm3, 3);
  fAcrylic->AddElement(C, 5);
  fAcrylic->AddElement(H, 8);
  fAcrylic->AddElement(O, 2);

  // Стекло колбы ФЭУ (боросиликатное) и фотокатод
  fGlass = nist->FindOrBuildMaterial("G4_Pyrex_Glass");
  fBialkali = new G4Material("SKCs", 3.0 * g / cm3, 3);   // K2CsSb
  fBialkali->AddElement(nist->FindOrBuildElement("K"), 2);
  fBialkali->AddElement(nist->FindOrBuildElement("Cs"), 1);
  fBialkali->AddElement(nist->FindOrBuildElement("Sb"), 1);

  // --- оптические свойства ---
  const auto E = PhotonEnergies();

  fLSYield = 10000. / MeV;     // внешний слой
  fGdLSYield = 9000. / MeV;    // Gd немного снижает световыход
  fLSmpt = MakeLSTable(fLSYield, 1.0);
  fGdLSmpt = MakeLSTable(fGdLSYield, 0.8);   // прозрачность Gd-сцинтиллятора немного хуже
  fLS->SetMaterialPropertiesTable(fLSmpt);
  fGdLS->SetMaterialPropertiesTable(fGdLSmpt);

  // Тушение по Бирксу (применяется G4Scintillation через G4EmSaturation)
  fLS->GetIonisation()->SetBirksConstant(0.1 * mm / MeV);
  fGdLS->GetIonisation()->SetBirksConstant(0.1 * mm / MeV);

  auto mptAcrylic = new G4MaterialPropertiesTable();
  mptAcrylic->AddProperty("RINDEX", E, Constant(1.49));
  mptAcrylic->AddProperty("ABSLENGTH", E, Scaled(kAbsAcrylic_m, m));
  fAcrylic->SetMaterialPropertiesTable(mptAcrylic);

  auto mptGlass = new G4MaterialPropertiesTable();
  mptGlass->AddProperty("RINDEX", E, Constant(1.48));
  mptGlass->AddProperty("ABSLENGTH", E, Constant(1. * m));
  fGlass->SetMaterialPropertiesTable(mptGlass);

  // Воздух и сталь без RINDEX: фотон, дошедший до стали, поглощается.
}

// ---------------------------------------------------------------------------
void DetectorConstruction::DefineSurfaces()
{
  const auto E = PhotonEnergies();

  // Майлар (алюминизированный): зеркальное отражение с коэффициентом fMylarR
  fMylarSurface = new G4OpticalSurface("Mylar", unified, polished, dielectric_metal);
  auto mptMylar = new G4MaterialPropertiesTable();
  mptMylar->AddProperty("REFLECTIVITY", E, Constant(fMylarR));
  fMylarSurface->SetMaterialPropertiesTable(mptMylar);

  // Фотокатод: всё поглощается, регистрируется с вероятностью QE(lambda)
  // (G4OpBoundaryProcess выставляет статус Detection)
  fCathodeSurface = new G4OpticalSurface("Cathode", unified, polished, dielectric_metal);
  auto mptCath = new G4MaterialPropertiesTable();
  mptCath->AddProperty("REFLECTIVITY", E, Constant(0.));
  mptCath->AddProperty("EFFICIENCY", E, kQE);
  fCathodeSurface->SetMaterialPropertiesTable(mptCath);
}

// ---------------------------------------------------------------------------
void DetectorConstruction::SetMylarReflectivity(G4double r)
{
  fMylarR = r;
  auto mpt = fMylarSurface->GetMaterialPropertiesTable();
  mpt->RemoveProperty("REFLECTIVITY");
  mpt->AddProperty("REFLECTIVITY", PhotonEnergies(), Constant(fMylarR));
  G4cout << "Отражательная способность майлара: " << fMylarR << G4endl;
}

// Масштаб световыхода — ТОЛЬКО для визуализации (чтобы видеть отдельные фотоны).
// Для расчётов должен быть 1.
void DetectorConstruction::SetLightYieldScale(G4double s)
{
  fLSmpt->AddConstProperty("SCINTILLATIONYIELD", fLSYield * s);
  fGdLSmpt->AddConstProperty("SCINTILLATIONYIELD", fGdLSYield * s);
  G4cout << "Световыход: внешний слой " << fLSYield * s * MeV << " фот/МэВ, мишень "
         << fGdLSYield * s * MeV << " фот/МэВ" << G4endl;
}
