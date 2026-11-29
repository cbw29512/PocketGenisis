# Deprivation and inherited constitution — disposable experiments

The original engine applies one health point per saturated need tick,
making severe hunger and thirst equally damaging. Correct the clock in
a separate treatment, not by changing food quantities or fertility.

Evidence: The physiology of survival: Fluid and food (Experimental
Physiology, DOI 10.1113/EP093194) distinguishes prolonged nutritional
deprivation from more acute fluid deprivation. Merck Manual Professional,
Dehydration in Children and Protein-Energy Undernutrition, documents
age-related vulnerability. These sources establish direction, NOT the
numeric coefficients below. Clinical survival durations are highly variable;
this is a sensitivity model, not a physiological survival predictor.

State: optional Citizen uint16 food_exposure and water_exposure remainders,
uint8 recovery_ticks; bounds <6000, <600 and <12 respectively. No extra
RNG. At saturated hunger/thirst accumulate separately, retain fractional
damage across interruptions, subtract threshold on damage. Age weight
adult/adolescent 100, child 200, infant 400; elder 150. Each damage
point costs 6000 food or 600 water exposure units. Apply both if due,
attribute lethal damage to water if its damage is due, otherwise food.
Health floor 1 only for founders. Recovery requires both needs <=24,
no illness and 12 consecutive ticks; ordinary shelter bonus remains
conditional on actual healing. Zero health is never revived. This is
an abstract severe-need proxy, not a food energy or water mass ledger.

Constitution: independent inherited 0..100 score, neutral 50; reuse
founding/inheritance helpers with unique seed domain. Scale exposure
rate by (125 - score/2) percent (integer, bounded); neutral exactly
unchanged. No immunity, fertility, disease exposure or food bonuses.
Constitution treatment requires deprivation clock, not vice versa.
Disease, activity, developmental nutrition and physiological units
remain separate qualification gates.

Compare family-provisioning vs deprivation-clock vs inherited-constitution
using matched maps/seeds. Include all deaths and capacity stops; record
scores and exposure at birth/death/samples. No persistence, no flash;
explicit schema refusal until qualified. Test neutral parity, age rates,
both injury sources, genuine lethal damage, healing and founder floor.
