// Career runtime and saved state (see careers.inc). Included before struct Missions, which holds
// one GtamsCareerState per career slot.
struct GtamsCareerJob {
  bool on = false, carry = false;  // a job is live; the load is with the player
  vec3 pickup{}, drop{};
  std::string call;                // phone message on a new job
  std::string what;                // "NEW JOB" HUD line
  std::string collectGoal, deliverGoal, dropName, payNote;
  float left = 0;                  // seconds on the clock
  long pay = 0;                    // before any deductions
  int bumps = 0;                   // crashes while carrying
  float bumpT = 0;                 // crash events arrive in bursts: count one per 1.5 s
  bool late = false;
  bool loose = false;                 // a loose clock: past it the load goes cold, the job is never lost
  int fareVeh = -1;                // the vehicle the passenger got into (index, generation): the ride is lost with it
  uint32_t fareGen = 0;
  vec3 door{};                     // where the passenger walks to at the drop (the destination's door)               // past the clock with the load aboard (careers whose load never walks off)
  const void *last = nullptr;      // the last job's main place, so a career does not repeat it
};
struct GtamsCareerState {
  float rep = 100;  // 0..100, saved
  int runs = 0;     // jobs done, saved
  float cool = 12;  // seconds until the next call (runtime)
  GtamsCareerJob job;
  Rng r{(uint32_t)time(nullptr)};
};
