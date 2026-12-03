#ifndef RunAction_h
#define RunAction_h 1

#include "G4UserRunAction.hh"
#include "G4Accumulable.hh"
#include "globals.hh"

class G4Run;

// Создаёт ntuple и открывает/закрывает ROOT-файл на каждый ран.
// Имя файла задаётся в макросе: /analysis/setFileName <имя>
// В конце рана печатает среднее число фотоэлектронов и разрешение (быстрая проверка).
class RunAction : public G4UserRunAction
{
public:
  RunAction();
  ~RunAction() override = default;

  void BeginOfRunAction(const G4Run*) override;
  void EndOfRunAction(const G4Run*) override;

  void AddEvent(G4double npe)
  {
    fN += 1.;
    fSum += npe;
    fSum2 += npe * npe;
  }

private:
  G4Accumulable<G4double> fN = 0.;
  G4Accumulable<G4double> fSum = 0.;
  G4Accumulable<G4double> fSum2 = 0.;
};

#endif
