#ifndef SteppingAction_h
#define SteppingAction_h 1

#include "G4UserSteppingAction.hh"

class EventAction;
class G4OpBoundaryProcess;

// Регистрация фотоэлектронов: оптический фотон, дошедший до фотокатода,
// получает от G4OpBoundaryProcess статус Detection с вероятностью QE(lambda)
// (свойство EFFICIENCY поверхности фотокатода). Номер ФЭУ = номер копии колбы.
class SteppingAction : public G4UserSteppingAction
{
public:
  explicit SteppingAction(EventAction* eventAction);
  ~SteppingAction() override = default;

  void UserSteppingAction(const G4Step* step) override;

private:
  EventAction* fEventAction;
  G4OpBoundaryProcess* fBoundary = nullptr;
};

#endif
