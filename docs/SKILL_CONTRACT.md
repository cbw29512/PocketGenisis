# Universal skills and apprenticeship — production contract
## State and definition of done
Core RPG potential, age and learned expertise are separate. Stable uint16
skill IDs, sparse bounded per-Pixel records, no allocation per tick. Initial
8 slots per Pixel, explicit capacity refusal (never evict or overwrite
learned skills). Each occupied record has ID, uint16 experience, uint8
bonus remainder. Zero ID means empty. Level derived from experience, 0–5.
No inherited XP. Newborns empty; death archive preserves records.
Level thresholds 20/100/250/400/600 successful actions at neutral learning
rate (100 XP/action); actual increments 80–120 XP from effective intelligence
if enabled. Saturating max 60000. This is provisional balance, not real
training times. All ranks usable even at low natural ability.
Registry planned: gathering, farming, cooking, hunting, fishing, carpentry,
masonry, boatwright, blacksmith, navigation, driving, scuba, aviation,
engineering, medicine, programming, spacecraft piloting and more. Stable
IDs never reused. Only gathering is enabled initially; other skills require
actual technology, equipment, environment, action, time and learning hooks.
No action unlock or skill from a name. Add fields only when needed.

## Gathering transaction
Actual paid portable food collection awards experience, once per action.
Level 0 can gather. Level 1–5 accumulates 1–5 twentieths of one optional
additional portion per successful food-gather action (5–25% theoretical
extra yield). Consume bonus opportunity even if capacity/surplus blocks it;
no banked free stock, no random draws, no bypass of existing hunger,
health, age, stock, action or carrying limits. Actual additional portion
debits tile and increments ledger; no added XP for the extra portion.
Food spoilage unchanged. Water collection unchanged. Skill learning and
bonus happen only in the authorized transaction; no idle XP.

## Mentorship contract
Separate lesson transaction: local healthy available adult expert/master
mentor, adolescent or older available learner, same enabled skill,
mentor strictly higher, learner below level 3. Both spend one action;
lesson provides bounded XP and cannot replace independent practice for
expert/master. No automatic pairing or lesson scheduling in first pilot:
must integrate with reservation/priority policy before autonomous use,
so idle reserved work cannot receive double actions. Future relationship
records use stable IDs, validate live/local mentor, reconcile loss/death;
record lesson events, optional mentor/apprentice pairing, no automatic
inheritance. Technology gate stays authoritative for advanced skills.

## Production gate
Host tests for bounds, birth/reset, learning, actual resource debit and
conservation, lesson eligibility/one action, capacity refusal and invalid
state; same seed lab comparison rpg-aging vs rpg-skills. Audit independent
attributes and long-run outcomes. Complete dexterity and adaptability,
mortal research, teaching scheduler, skill registry action adapters,
versioned active/archive codec and migration/replay, capacity/PSRAM,
power-cut and soak tests, observer UI, and staged device rollout. No
claim of production until all selected release gates pass. Existing
firmware and old save unchanged; experimental flags refuse persistence.


## Planned military service skills
Military roles use distinct learned skills and persistent service rank, not automatic expertise from an occupation name. Warrior/infantry training, mounted service, protected service, specialist equipment operation, vehicle operation, logistics, military care and leadership are planned skill exposures. Training spends real duty time and equipment/supplies; do not credit civilian XP or productivity for the same action. Reuse the common skill and mentorship contract; no new enabled skill IDs until actual actions and persistence are qualified. Rank is separate from the ordinary 0–5 skill/technology levels. See MILITARY_ECONOMY_CONTRACT.md.
