# Realms of Emberfall 0.78.0

The two raid dungeons ask for a team now, and there are five new bosses on the way through them. **The protocol is v50: everybody needs the new client**, and an old one is told so when it connects. The database is unchanged (schema v20). Update the server and the clients together.

## Downloads

- `EmberfallSetup-0.78.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.78.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **Blue marks are for standing in.** In the two raid dungeons some marks on the ground have to be held: so many people in each, or it hits everybody. Another is a blow too heavy for one, divided among all who stand in it together. A count over each mark shows how many are there, and for those to hold also how many it takes.
- **Tanks have to take turns.** Some bosses wear down whoever holds them, a little more each time. The number on the icon says how far it has gone. Somebody else has to taunt the boss away until it has worn off.
- **Five new bosses on the way.** Gatewarden Korrum and the masons Orrek and Ildra in the Obsidian Citadel, Broodwarden Sethra and Old Ashback in the Emberwyrm's Lair. The two masons fall together or not at all. Each has a model made for it, three epic pieces of its own, and a lockout of 20 hours like the other raid bosses.
- **The Obsidian Tyrant and the Emberwyrm are much harder.** They used to fall in about a minute. Now it takes five to seven, and a raid that works together. Bring at least twelve at level 60, with good gear.
- **Raid dungeons grow with the raid.** Everything in them has more health, and hits a little harder (35 % at the most), for each player beyond twelve.
- **A new title and a new deed** for all five of the new bosses.
- **High Priest Vaurn is milder.** One player with hired company has a fair chance against him now.

# Realms of Emberfall 0.77.0

There is a story for the last ten levels now, and something to do alone at every one of them. The protocol is still v49 and the database is unchanged (schema v20): clients of 0.76.0 can still play, but only the new one knows the new quest items and creatures by sight. An old client shows the two rewards at the end of the story by name only, so update it before you choose. It also does not know the new camps on the Stormcrown, so movement can stutter near them. Update the server first.

## Downloads

- `EmberfallSetup-0.77.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.77.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **Six and One.** An old woman on the Stormcrown has counted the shells in the Emberwyrm's nest: six shells, and seven hollows. Twelve parts, from level 51 to 60, on the Stormcrown and in the Ashen Reach, all to be done alone, with a choice of two pieces for the ear and a title for whoever sees it through. Talk to Nestwatcher Gisla Rook at the outpost of the Stormcrown Peaks.
- **Two last lessons for every class**, 28 in all, for what it learns between 52 and 59. You need not have taken the earlier ones.
- **Twelve errands to do alone**, so that every level up to 60 has something for one player.
- **Four quests for raids** in the Obsidian Citadel and the Emberwyrm's Lair, and one for a delve in company.
- **Three new creatures**: glass thralls in the Ashen Reach, stormlost climbers and wyrmcallers on the Stormcrown.
- **A recruiter on the Stormcrown**, with four new people for hire.

# Realms of Emberfall 0.76.0

Levels take longer now, and there is much more to do between 35 and 50. The protocol is still v49 and the database is unchanged (schema v20): clients of 0.75.0 can still play, but only the new one knows the new quest items. An old client shows the two rewards at the end of the new story by name only, without what they do, so update it before you choose. Update the server first.

## Downloads

- `EmberfallSetup-0.76.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.76.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **Levels take longer.** The first five are as quick as before. After that kills and quests give less and less experience, until from level 15 on a level takes about three to four times as long as it did. Nobody loses a level or any experience they have.
- **Dying costs half as much**: 5 % of a level, not 10 %.
- **The Last Post.** Sixty years of letters lie undelivered in the Frostveil Tundra, and somebody has to take them round. Twelve parts, from about level 36 to 50, across the Tundra, the Cinderspire Wastes and the Ashen Reach, with a choice of neck piece and a title for whoever delivers the last one.
- **Two more lessons for every class**, 28 in all, for what it learns between 36 and 49. You need not have taken the earlier ones.
- **Five quests for three dungeons**: the Stormspire Ruins, the Gloomroot Caverns and the Deathless Sanctum. A hired companion counts as company.
- **Thirteen errands to do alone**, so that every level up to 50 has something for one player.
- **Recruiters at two more camps**, in the Frostveil Tundra and the Ashen Reach, with eight new people for hire.
- **New looks for 33 people** who had stood about as figures of blocks: soulbinders, bounty clerks, artisans, stewards and others.
- **The hall-stewards of the three cities have moved a few steps.** They had been standing in the same spot as the muster-masters.

# Realms of Emberfall 0.75.0

Somebody has now played the whole road from level 1 to 35, with all fourteen classes. It was a robot, and this release puts right what it tripped over. The protocol is still v49 and the database is unchanged (schema v20): clients of 0.74.0 can still play. Update the server first.

## Downloads

- `EmberfallSetup-0.75.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.75.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **Named creatures come when you need them.** If you have a quest for one that is not always about, slay whoever holds its place, and it is the next to come there. Before, you could wait for hours. (In raids it is still a matter of luck.)
- **A lost letter is not the end of a quest.** Whoever gave it to you has another, and the map shows you the way back to them.
- **Recruiters at three camps**: the Duskmere Shore, the Redrock Badlands and the Shattered Steppe, each with four new people for hire. You no longer have to walk back to a city for company before a dungeon.
- **The map shows where to go for twelve more quests**, those that collect things many creatures carry.
- **Hints for the hard ones**: the guide card says how to find a named creature, and when to bring company.
- **The drover's bells** on the Shattered Steppe no longer send one player alone against three wolves at once.
- A quest whose reward is a bag now tells you why you cannot take it yet.

# Realms of Emberfall 0.74.0

Levels 20 to 35. The protocol is still v49 and the database is unchanged (schema v20): clients of 0.73.0 can still play, but only the new one shows the new camps' tents and knows the new quest items. Update the server first.

## Downloads

- `EmberfallSetup-0.74.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.74.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **One story for all three cities.** The last emperor's crown was cut in three, and a keeper set over each third. Now somebody is collecting them. Eleven parts lead from the Redrock Badlands to the top of the Stormspire and home again, from about level 21 to 35, with a choice of ring near the end and a title for whoever finishes.
- **Two more lessons for every class**, 28 in all, for what it learns after level 20: facing three enemies at once, a servant of the storm, healing somebody who is all but dead, finishing a creature while it runs from you in fear. You need not have taken the first ones.
- **Two quests for each of three dungeons**: the Cinderdeep Mines, the Hollowmere Crypts and the Stormspire Ruins. They ask for company, and a hired companion counts.
- **Eight errands to do alone**, so that every level up to 35 has something for one player, from whichever city you come.
- **Ten new camps** in the Hollowpine Forest, the Gloomfen Bog and the Shattered Steppe, and six new people to meet.

# Realms of Emberfall 0.73.0

Levels 10 to 20, and fighting side by side. The protocol is still v49 and the database is unchanged (schema v20): clients of 0.72.0 can still play, but only the new one shows the new camps' tents and the new cloaks. Update the server first.

## Downloads

- `EmberfallSetup-0.73.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.73.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **Three stories, one for each city**, open to everybody. A patrol of the Emberhold Watch has gone missing in the fens; somebody is writing on the reeds in Thornwood's oldest tongue; and Cragmouth's drowned bell is ringing again. Each has five parts, from level 11 or 12, and ends in the Sunken Bastion with a choice of cloak.
- **Lessons in company** from Old Campaigner Hettie Rusk, in the Saltmarsh Fens camp, from level 8 on: fighting side by side, your own part in a group (in front, healing, or waiting your moment), one enemy at a time, and a first trip into Mirefang Hollow.
- **A hired companion counts as company** in all of it, so nobody has to wait for a group.
- **Something to do alone at every level up to 20**, from whichever city you come, and people who send you on to the next land when you are ready for it.
- **New camps**: restless dead, skulk hexers and webspinners in the Saltmarsh Fens, and more mirefolk spearmen on the Duskmere Shore.
- **A title** for whoever sees all three stories to their end.

# Realms of Emberfall 0.72.0

Class lessons. The protocol is still v49 and the database is unchanged (schema v20): clients of 0.71.0 can still play, but only the new one shows the lessons on the guide card. Update the server first.

## Downloads

- `EmberfallSetup-0.72.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.72.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **Lessons for every class**: three short quests each, from level 3 on, that teach what your class does best. Let your servant take the blows, keep three songs going, put one creature to sleep while you fight another, draw a beast off a friend, shake one off onto somebody bigger, or play dead.
- **Your trainer gives them**, and any other trainer of your class, in whichever city, will hear how it went. Warriors and rogues have teachers of their own in all three cities now, and monks in Emberhold.
- **The guide card** says how each step is done, and where your nearest teacher is. You are told when a new level opens a lesson.
- **Rewards**: experience, coin for your next scroll, a piece of armour each time, and a title for the last.
- **The trainer's window no longer opens under the minimap and the quest list**, where they covered the Buy buttons.

# Realms of Emberfall 0.71.0

The first hour. The protocol is now v49: **update the server and the clients together**. The database is unchanged (schema v20).

## Downloads

- `EmberfallSetup-0.71.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.71.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **First steps**: in each of the three cities a guide by a small practice yard takes new characters through walking, fighting a straw dummy, using an ability, resting, putting on armour, and a first real fight outside the gate. A card says what to do and with which key, and an arrow and a light on the ground show where. "Skip this" ends it, and the guide will start it again if you ask.
- **Tips** the first time something matters: a death, a full pack, a new spell, a creature that is too strong, and eleven more. Each is shown once.
- **What next?** With no quest in hand, the list at the side says who has one for your level, and where.
- **Quests for every level from 1 to 10 in each city**, among them one for a first companion, whose first hire is free, and one for a first delve.
- **Your body on the map**: when you die, the minimap and the map show where your things lie.
- **Talking and looting without a target**: T and L now take whoever, or whatever body, is right beside you.
- **Settings have a "Help" page** to switch the tips and suggestions off, or to see all the tips again.
- The easiest creatures now live nearest the gates.

# Realms of Emberfall 0.70.0

Guild halls. The protocol is now v48: **update the server and the clients together**. The database is upgraded to schema v20 at the server's first start: **back it up before**.

## Downloads

- `EmberfallSetup-0.70.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.70.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **Guild halls**: a lodge, a great hall and a keep, bought one after the other out of the guild bank. Hall-stewards in Emberhold, Thornwood and Cragmouth sell them. Once your guild has one, a steward shows you in, or type `/hall` in a city.
- **More room in the guild bank**: each hall has a vault, up to 200 places in all, and a banker of its own. The great hall has a supplier and three crafting stations too, the keep all six and an auctioneer.
- **Trophies**: 22 things that bosses, named creatures and world events leave to the guild that beats them, to stand in the hall with the winner's name.
- **Crests**: make one from patterns, signs and colours. Every member wears it on their cloak, and it hangs in the hall.
- **Guests**: open the hall's doors, and anybody may come and look.

# Realms of Emberfall 0.69.0

Deeper delves. The protocol is now v47: **update the server and the clients together**. The database is upgraded to schema v19 at the server's first start: **back it up before**.

## Downloads

- `EmberfallSetup-0.69.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.69.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **Elder keepers** wait on every fifth floor of a delve: eight of them, larger and harder than the rest.
- **Hoards**: behind each elder is a chest, and you choose what you take. There are 32 pieces of gear in them that are found nowhere else.
- **Doors** keep you out of the keeper's room until the floor's task is done.
- **New tasks**: break the wards, free a captive, or hold a lamp against all who come to put it out.
- **The Red Muster**: a new kind of place, held by orcs who are still waiting for their war.
- **A list for those who go alone**, with or without hired companions, beside the week's list.

# Realms of Emberfall 0.68.0

Make your own character. The protocol is now v46: **update the server and the clients together**. The database is upgraded to schema v18 at the server's first start: **back it up before**.

## Downloads

- `EmberfallSetup-0.68.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.68.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **Choose your face**: five faces for every race and gender, with hairstyles, beards, markings, and the colours of skin, hair and eyes. Try them on as you make a character, or press "Surprise me".
- **Everybody sees the look you chose**, whatever you wear.
- **Barbers** have opened in Emberhold, Thornwood and Cragmouth. Characters you already have keep their look, and their first visit is free.
- **Masks and veils show** on your face.

# Realms of Emberfall 0.67.0

Every people in its own body. The protocol is still v45 and the database is unchanged: servers and clients of 0.66.0 and 0.67.0 work together.

## Downloads

- `EmberfallSetup-0.67.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.67.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **The women of the Morrok, Deepkin, Tinkerling and Hollowfolk** have bodies, faces and hair of their own.
- **Frostmane and Duskborn look like peoples of their own**: tall, fair clansfolk with plaits, beards and war paint; grey exiles with long ears and white hair.
- **Every race has its own clothes** for cloth, leather, chain and plate, and all the armour and cloaks fit.
- Your characters keep everything they have; only how they look changes.

# Realms of Emberfall 0.66.0

A full set of armour, and cloaks. The protocol is now v45: **update the server and the clients together**. The database is unchanged.

## Downloads

- `EmberfallSetup-0.66.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.66.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **The rest of your armour shows**: breastplates, sleeves, bracers and leggings, in cloth, leather, chain and plate, finer with every second tier.
- **Cloaks and shawls** hang from your shoulders, swing as you walk and stream behind you when you run or ride.
- **Your characters wear their gear on the character select screen.**
- **Hide your helmet** if you would rather show your face: tick the box in the inventory window, or type `/helmet`. It still protects you.

# Realms of Emberfall 0.65.0

Armour you can see. The protocol is now v44: **update the server and the clients together**. The database is unchanged.

## Downloads

- `EmberfallSetup-0.65.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.65.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **Your armour shows**: helmets and hoods, shoulders, gloves, belts and boots are drawn on every character, yours and everyone else's.
- **Better armour looks better**: cloth, leather, chain and plate each come in eight tiers from level 1 to 54, every tier in colours of its own and with four grades of shape between them.
- **Every race wears them**, each piece fitted to the body. Hired companions wear theirs too.

# Realms of Emberfall 0.64.0

Dungeons with carved pieces of their own. The protocol is now v43: **update the server and the clients together**. The database schema moves to v17 by itself at the first start.

**For servers:** back up the database before updating. Going back to an older server means restoring that backup.

## Downloads

- `EmberfallSetup-0.64.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.64.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **Every dungeon has its own look**: carved archways with their doors folded back, columns, wall carvings, worked ceilings and statues in the niches, made for crypts, ruins, temples, the citadel, mines, caves and
  the dragon's lair. The delves have them too.
- **Stairs lead out**: look for the daylight above them.
- **A larger guild bank**: a guild's leader can buy up to 96 places with the coin in the bank.
- **Daily limits**: the leader decides how much each rank may take out in a day.

# Realms of Emberfall 0.63.0

Giants, drakes and a guild bank. The protocol is now v42: **update the server and the clients together**. The database schema moves to v16 by itself at the first start.

**For servers:** back up the database before updating. Going back to an older server means restoring that backup.

## Downloads

- `EmberfallSetup-0.63.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.63.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **A guild bank**: any banker keeps 48 places and a purse for your whole guild. Officers put in and take out, members put in, everyone can look, and a list shows who moved what.
  A guild must empty its bank before it can be disbanded.
- **Giants, ogres and golems with bodies of their own**: frost giants with ice axes, storm giants with bronze spears, ogres with spiked clubs, golems of mossy boulders and of floating storm stone.
- **Three new drakes**: basalt with a hammer for a tail, cinder with a burning mane, and storm, which never lands.
- **Giants put their weapons away** to sit, eat and work at their camps.

# Realms of Emberfall 0.62.0

The cities come under attack. The protocol is now v41: **update the server and the clients together**. The database schema stays v15.

## Downloads

- `EmberfallSetup-0.62.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.62.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **Hold the gate**: raiders march on Emberhold, Thornwood and Cragmouth, two different attacks on each, for levels 5 to 58. The city watch turns out and fights beside you, but
  cannot win alone. Falling there costs no experience, and raiders leave alone whoever is too low or too high in level for the attack, and whoever has just arrived, unless they strike first.
- **What nobody stops gets worse**: a rift left open lets something out, a raid that gets through goes on to a city. The event panel says what is at stake.
- **Marks for your deeds**: a flame over your name for all to see, from the Spark at 25 points to the Beacon at 700. The journal's deeds page shows how far the next one is.
- **New deeds and a title** for those who hold the gates.

# Realms of Emberfall 0.61.0

Fixes from an outside audit. The protocol stays v40 and the database schema v15, so a 0.60.0 client still connects; update both for all of the fixes.

**For servers:** `client_download_url` must now be an https address (or empty): the server does not start with an http one.

## Downloads

- `EmberfallSetup-0.61.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.61.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **Delves are won by those they were made for**: nobody comes late to a floor far beneath them, or to one whose
  keeper is awake (whoever was on that floor before may come back to it). Once it is won, the party and its opener's group may join as always.
- **World events pay for a part in them**: not for a single scratch, nor to those far too low for them.
- **Hired companions break off when you fall**, and are back when you are up again.
- **Being poisoned keeps you in the fight**, and the ferry does not wait for anyone who is in one.
- **Dark delves are dark**: the torches burn low there.
- **Tidier windows**: panels fit their text, one shopkeeper's window closes another's, and Escape closes Settings.
- **Safer logins**, and server addresses may be IPv6 (`[::1]:7777`).

# Realms of Emberfall 0.60.0

Creatures of our own. Only the client changes: the protocol stays v40 and the database schema v15, so a 0.59.0 client can still connect, but
**update the server and the clients together**, or an older client draws the new creatures as plain shapes.

## Downloads

- `EmberfallSetup-0.60.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.60.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **Snakes that are snakes.** Vipers, asps, cobras, the bog serpent and Hissra the Coiled slither, rear up and strike.
- **New creatures**: the basilisk, harpies, thunderhawks, herons, ghouls, imps and riftlings have bodies of their own.
- **Animals fight with their bodies**: wolves bite, boars toss, spiders rear, crabs pinch, dragons breathe fire, and all of them flinch and fall.
- **The first creatures you meet** (rats, rooks, spiderlings, beetles, piglets) are no longer plain shapes.

# Realms of Emberfall 0.59.0

Delves. The protocol is v40: **both the server and the clients must be updated**; an older client is told so when it
connects. The database goes to schema v15 by itself at the first start (one new table): make a backup first, as always.

## Downloads

- `EmberfallSetup-0.59.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.59.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **Delves: short dungeons that are never the same twice**, for one to six players from about level 5, with hired companions filling in. Talk to
  the delve-warden in any city, pick one of three ways down, and go.
- **A floor takes a few minutes**: put down enough of those who live there, and its keeper wakes. Slay the keeper, and a stair leads further down.
- **You choose how hard.** Every floor is a little harder and pays a little better. Begin anywhere up to one floor past your deepest.
- **Every floor has a twist**: quick creatures, no light, a roof coming down, bodies that burst, and more. Two of them from floor 5, three from floor 10.
- **The week's list** at the wardens' shows who went deepest.
- **Floors pay tallies**, coin and experience. The wardens have 24 new pieces of gear for tallies: shoulders, rings and necklaces.
- **Lost your connection?** While the delve is open (five minutes, if nobody else is in it) you come back to it, on the floor your
  party has reached by then. If it is full by then, you wait at the door and `/delve join` takes you in when there is room. Friends in your group can follow you down from any city.
- **Six new deeds and three new titles.**
- New commands: `/delve` tells where you are, `/delve join`, `/delve deeper`, `/delve leave`.

# Realms of Emberfall 0.58.0

World events. The protocol is v39: **both the server and the clients must be updated**; an older client is told so when it
connects. The database schema (v14) is unchanged.

## Downloads

- `EmberfallSetup-0.58.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.58.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **Now and then a land comes under attack.** Raiders march on a road in waves, a rift opens and has to be shut, or a giant comes
  wandering through. There are 26 such events for levels 1 to 60, chosen to suit whoever is about.
- **Everyone nearby can join, no group needed.** What you do is what counts: harm done, wounds healed, blows taken, and what your pets and
  companions do for you. The more people come, the tougher it gets.
- **The heralds call them** three minutes ahead, in the cities and to everyone whom it suits. In a city, one click takes you there.
- **See how it goes** beside the minimap: what to do, how far along it is, how long is left and how much you have done. The maps show where.
- **It pays**: experience, coin and muster tokens. The new mustermasters in the three cities have 24 new belts, bracers and earrings for
  tokens.
- **Seven new deeds and two new titles**, for those who come when the heralds call.
- New commands: `/events` tells what is on, `/events go` takes you there from a city.
- **Fixed**: bounty clerks, artisans, soulbinders and suppliers wore every hat, cape and head of hair at once.

# Realms of Emberfall 0.57.0

The group board. The protocol is v38: **both the server and the clients must be updated**; an older client is told so when it
connects. The database schema (v14) is unchanged.

## Downloads

- `EmberfallSetup-0.57.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.57.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **Looking for company? Put it on the board.** Press N anywhere, or talk to the herald in a city: Piers Lanthorn in Emberhold, Leafcaller
  Ysmere in Thornwood, Bellman Gudrun Tock in Cragmouth. Say what you are after, where, for which levels and whom you still need. Notices
  that suit you are at the top.
- **Ask, and be let in.** One click asks to join; whoever put up the notice says yes or no. Leading a group? Ask to bring all of it to a
  raid. In a hurry, `/lfg` and a few words will do.
- **The heralds cry it.** Whoever is about in the city hears who seeks company, and players without a group are told of new notices that
  suit them.
- **Your companions have started talking to each other.** Two of them, on the road, when nothing is trying to eat anyone.
- **Tick boxes can be seen** before they are ticked, in Settings and everywhere else.

# Realms of Emberfall 0.56.0

Deeds, and companions who become friends. The protocol is v37: **both the server and the clients must be updated**; an older
client is told so when it connects. The database schema (v14) is unchanged.

## Downloads

- `EmberfallSetup-0.56.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.56.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **A page for your deeds.** The journal (U) has a new page with 46 of them: zones walked, creatures put down, bosses slain, bounties
  and contracts, things made, people hired. Each is worth points, and those you are still at show how far along you are. Your
  level, finished quests and contracts count already; kills, travels and crafts are counted from now on.
- **Everyone you hire has something on their mind.** Each of the 24 companions has an errand: point at their row to read it, and see
  to it with them at your side. After that they are a friend. They ask less from then on, and they will carry a present from you.
- **Keepsakes.** The bounty clerks have a small drawer beside the chest: for twelve seals, something that keeps a companion standing,
  keeps them sharp, or steadies a healer's hands. Give it to a friend from the menu on their row. They keep it between hires, and
  give it back if you ask.

# Realms of Emberfall 0.55.0

Hired companions. The protocol is v36: **both the server and the clients must be updated**; an older client is told so when it
connects. The database gains one column (schema v14), added when the new server first starts: back it up first.

## Downloads

- `EmberfallSetup-0.55.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.55.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **Short of a group? Hire one.** Each city has a recruiter now: Paymaster Gerda Holt in Emberhold, Roadwarden Tamsil in Thornwood and
  Musterer Odrik Coalhand in Cragmouth. From level 5 you may hire up to three of their people for two hours at your side:
  shieldbearers who stand in front, menders who heal, sparkcallers and bowhands who hurt things from afar. Twenty-four in all.
- **They know what they are doing.** They fight at your level, keep up with you from zone to zone, call monsters off you, heal whoever
  needs it and walk out of the marks on the ground (mostly). They are not quite what a real player is, and take no loot.
- **They fill the empty places.** A group is still six, and players come first. With them, one or two of you can take on a dungeon, its
  boss, or a weekly contract. They do not come along to raids.
- **Order them about** from their panel, with `/companion attack`, `follow`, `hold` or `stand down`, or from the hotbar (drag the
  orders there from the skills window, J). Add a name to order just one.

# Realms of Emberfall 0.54.0

Boss fights in stages, weekly contracts and titles. The protocol is v35: **both the server and the clients must be updated**;
an older client is told so when it connects. The database schema (v13) is unchanged.

## Downloads

- `EmberfallSetup-0.54.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.54.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **Boss fights change as they go.** Hurt a boss enough and its fight enters a new stage, with a new attack to learn. Most
  dungeon bosses have two stages; High Priest Vaurn and the two raid bosses have three. The notches on a boss's health bar show
  where the next one begins.
- **Every named creature has a move of its own** now, shown on the ground before it lands as the bosses' are: Hissra's lunge,
  Captain Saltgrave's cutlass, Silkmother Ysk's falling nets and the rest. One kind of ordinary creature in each dungeon has a
  small one too.
- **Contracts.** Each bounty clerk has one contract a week, for a group: a dungeon swept from the gate to its boss, or a long
  hunt. Its kills count only with two or more of your group at them (six for the raiders' one). It pays six seals, coin and
  experience. New ones go up on Mondays.
- **Titles.** Twenty-six of them, for finishing an outpost's quests, slaying each boss, your epic, contracts fulfilled and levels
  reached. Pick yours in the journal (U) under Titles, or with `/title`. Everybody sees it after your name.
- **Open windows lie on top.** The journal and the other windows of its kind no longer have the quest tracker and the minimap
  drawn over them.

## Known limitations

- The Known limitations of earlier releases still apply, except those a later release lists as fixed:
  see the full notes in [docs/RELEASE_NOTES.md](https://github.com/Kujio/realms-of-emberfall/blob/main/docs/RELEASE_NOTES.md).
- Bosses slain before this release do not count towards titles; quests finished before it do.

# Realms of Emberfall 0.53.0

Boss fights and quest guidance. The protocol is v34: **both the server and the clients must be updated**; an older client is
told so when it connects. The database schema (v13) is unchanged.

## Downloads

- `EmberfallSetup-0.53.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.53.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **Watch the ground.** When a boss gathers itself for its great attack, the ground it will hit turns red and fills up. Be off
  it when it is full and you are not touched. Every dungeon boss has one of its own, from the Rattle King's storm of bones to
  the Emberwyrm's breath, and so do Chief Grubb, the Tunnel Queen, the Rusted Sentinel and the Glass Marshal.
- **They hit harder.** What can be avoided hurts more if it is not. The name of the attack and the time left are shown at your
  feet, in red while you stand where it will land.
- **Who has work for you.** A gold "!" over someone's head means a quest for you, a blue "!" a bounty, and a gold "?" that they
  are waiting for you.
- **Where to go.** Hunting grounds, people to see and the ways to other zones are gold on the minimap and the map (M), and the
  world map has a star on each zone your quests take you to. Untick "Show on the maps" in the journal (U) to leave one out.
- **The low-health glow** surrounds the whole screen now (it showed in one corner), and a level gained flashes gold again.
- **Share a quest.** In a group, Share in the journal offers a quest or a bounty to your friends nearby. Epic quests are yours alone.

## Known limitations

- The Known limitations of earlier releases still apply, except those a later release lists as fixed:
  see the full notes in [docs/RELEASE_NOTES.md](https://github.com/Kujio/realms-of-emberfall/blob/main/docs/RELEASE_NOTES.md).
- Pets are not hit by the attacks shown on the ground.
- Quests hidden from the maps are shown again the next time you log in.

# Realms of Emberfall 0.52.0

Quests and bounties. The protocol (v33) and the database schema (v13) are unchanged, but the layouts of six zones are not
(Redrock Badlands, Hollowpine Forest, Gloomfen Bog, Frostveil Tundra, Cinderspire Wastes, Stormcrown Peaks): a 0.51.0 client
still connects to a 0.52.0 server, but in those zones it says its copy differs and asks to be updated. Until it is, it does
not draw the new camps' tents and stutters against them, and shows the new items without their icons and details.

## Downloads

- `EmberfallSetup-0.52.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.52.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **Six new outposts.** The Redrock, the Hollowpine, the Gloomfen, the Frostveil, the Cinderspire and the Stormcrown each have
  a camp in the wilds, with a fire, a merchant, a soulbinder and someone who needs help.
- **48 new quests for levels 20 to 60.** They lead from outpost to outpost and into the dungeons of their levels, and tell
  what is eating the forests from below, and who is calling the Emberwyrm by name.
- **Bounty boards.** Eight clerks post three bounties a day each, for beasts, dungeons and named monsters. Each can be done
  once a day; new ones go up at 08:00 UTC.
- **Bounty seals.** Bounties pay in coin and in copper, silver or gold seals. Bring the clerk eight and choose something from
  the chest: 32 new rings, cloaks, masks, necklaces and earrings that are found nowhere else.
- **Choose your reward.** The last quest of a chain, and every dungeon boss quest from the Rattle King to the Emberwyrm, lets
  you choose from what your class can wear, with the item's details against what you have on. When only one
  of them is for your class, you are simply given it.
- **Abandon without loss.** Giving up a quest returns the trade goods or seals you had already handed over for it.

## Known limitations

- The Known limitations of earlier releases still apply, except those a later release lists as fixed:
  see the full notes in [docs/RELEASE_NOTES.md](https://github.com/Kujio/realms-of-emberfall/blob/main/docs/RELEASE_NOTES.md).
- Boss quests already done under an earlier version cannot be done again for a choice.

# Realms of Emberfall 0.51.0

Trades and quiet moments. The protocol (v33) and the database schema (v13) are unchanged, but the three starting cities'
layouts are not: a 0.50.0 client still connects to a 0.51.0 server, but in those cities it says its copy differs and asks
to be updated. Until it is, it does not draw the smithy or the wash place and stutters against them, and the smith and the
washer go about their work with things it does not know in hand.

## Downloads

- `EmberfallSetup-0.51.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.51.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **A smith in every starting city.** By day, at a smithy with a glowing hearth, the smith heats the iron with the tongs,
  beats it on the anvil and quenches it in the tub, with a word now and then.
- **A washer too.** Water drawn at the city's well, the washing scrubbed on the board and hung out on the line.
- **A mount with a mind of its own.** Sit still in the saddle a moment and your mount looks about, and now and then shakes
  itself.
- **Mornings in the wild.** Those sleeping by a camp's fire doze with their heads down, and stretch as they get up at dawn.
  Late in the night the one on watch nods off now and then, and comes to with a start: a chance to slip past.

## Known limitations

- The Known limitations of earlier releases still apply, except those a later release lists as fixed:
  see the full notes in [docs/RELEASE_NOTES.md](https://github.com/Kujio/realms-of-emberfall/blob/main/docs/RELEASE_NOTES.md).
- The smith's iron and the washer's washing are only the props' own.
- A mount under a still rider neither grazes nor paws the ground.

# Realms of Emberfall 0.50.0

Breakfast at dawn. The protocol (v33), the database schema (v13) and the zones' layouts are unchanged, so 0.49.0 and 0.50.0
clients and servers work with each other. A 0.49.0 client draws a plain box for what a camp keeps by its fire overnight.

## Downloads

- `EmberfallSetup-0.50.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.50.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **Supper leaves something for the morning.** When a wild camp has eaten its supper, what is left lies by the fire all night:
  meat or fish tied up in a cloth, or the kobolds' stew with a lid and a stone on it.
- **Breakfast at dawn.** The one on watch warms it over the fire while the rest sleep on, then calls them up. They eat at their
  seats with a word or two, and only then start the day's errands.
- **The watch wakes the camp.** A camp with nothing left is called up at dawn all the same, in its people's own voice, and
  gets up together rather than one by one.
- A fight calls breakfast off, as it does supper. Until the call the sleepers stay as easy to creep past as they are by night.

## Known limitations

- The Known limitations of earlier releases still apply, except those a later release lists as fixed:
  see the full notes in [docs/RELEASE_NOTES.md](https://github.com/Kujio/realms-of-emberfall/blob/main/docs/RELEASE_NOTES.md).
- The cultists have no meals: what they bring home is an offering for their flame.
- Nobody can take what a camp keeps by its fire.

# Realms of Emberfall 0.49.0

At the trough. Only the client changes: the protocol (v33), the database schema (v13) and the zones' layouts are as they
were, so 0.48.0 and 0.49.0 clients and servers work with each other. A 0.48.0 client sees the mounts stand as before.

## Downloads

- `EmberfallSetup-0.49.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.49.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **The mounts drink.** When the groom has poured water into a trough, the boar or wolf on either side of it steps up, lowers
  its head and drinks, looks up now and then, and steps back to its place.
- **They like the brush.** A mount being brushed comes up to the rail, holds its head down and goes with the strokes,
  then shakes itself.
- **They look at you.** Walk up to the rail and the mounts turn their heads to look, for a while.
- The troughs now stand right under the rail, so they can be filled from one side and drunk from on the other.

## Known limitations

- The Known limitations of earlier releases still apply, except those a later release lists as fixed:
  see the full notes in [docs/RELEASE_NOTES.md](https://github.com/Kujio/realms-of-emberfall/blob/main/docs/RELEASE_NOTES.md).
- The stag beetle has no neck to lower: it does not drink.
- The water in a trough does not go down, and two players may see a mount lift its head at different moments.

# Realms of Emberfall 0.48.0

Supper by the fire. The protocol (v33), the database schema (v13) and the zones' layouts are unchanged, so a 0.47.0
client connects and plays on. Until it is updated it does not know the new cooking and food models: while a camp's
supper cooks it draws a plain box over the fire, and the camp eats empty-handed.

## Downloads

- `EmberfallSetup-0.48.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.48.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **Supper before bed.** At nightfall a wild camp with food by its fire (game, fish, or a sack of stores) cooks
  before it turns in. Once the watch has built the fire up, one of them takes the food to the fire and cooks it:
  game turns on a spit, the kobolds' stores bubble in a pot, the mirefolk's fish lean on sticks round the coals.
- **Grub's up.** The cook calls the rest to eat. Each sits at its own place round the fire with a portion in one
  hand (a joint, a bowl, a fish on a stick), raises it to its mouth now and then, and talks over the meal in its own
  voice. When supper is over they turn in as before.
- **The fire is banked for cooking.** While something cooks over it the fire burns low under the spit or pot.
- **The last of the food is kept.** By day a camp works through what it brings home, but it now leaves the last of
  its food for supper, which uses up one.
- Supper is called off if someone raises the alarm, the cook is struck down, dawn comes, or nobody starts cooking
  within a minute and a half. The cultists have no supper: what they bring home is an offering for their flame.

## Known limitations

- The Known limitations of earlier releases still apply, except those a later release lists as fixed:
  see the full notes in [docs/RELEASE_NOTES.md](https://github.com/Kujio/realms-of-emberfall/blob/main/docs/RELEASE_NOTES.md).
- The food is not seen being shared out: each eater has its portion in hand as soon as supper is served.
- A camp eats the same meal however much food it brought home: supper always uses up just one of the pile.

# Realms of Emberfall 0.47.0

Seeing to the animals. The protocol (v33) and the database schema (v13) are unchanged, but the three starting cities'
layouts are not: a 0.46.0 client still connects to a 0.47.0 server, but in those cities it says its copy differs and asks
to be updated. Until it is, it does not draw the water butt by each pen and stutters against it; nor does it know the
bucket and the brush, so the groom goes about its work empty-handed, with the old working motion of the arms.

## Downloads

- `EmberfallSetup-0.47.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.47.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **A groom at every stable.** Each starting city has one (Wat Hollin in Emberhold, Pip Thistledown in Thornwood, Dagny
  Hearthrock in Cragmouth), who sees to the mounts at the stablemaster's rail all day.
- **Round and round.** It fills a bucket at the new water butt by the end of the rail and pours it into each trough, then
  leaves the bucket, takes a brush from the stand beside the butt and brushes each mount's head in turn, and starts again.
  Now and then it says so, in its city's voice.
- **One hand full.** The bucket hangs from one hand and the brush is held in it upright, so the groom walks with its arms
  swinging and talks with its free hand. Pouring, it holds the bucket out in both hands and tips it; brushing, it strokes
  up and down with one hand on the beast.
- Like the rest of the townsfolk it stops for a word with its neighbours, hears the town's news and runs from a fight, but
  never in the middle of a task. Hail it at its work and it stops to answer.

## Known limitations

- The Known limitations of earlier releases still apply, except those a later release lists as fixed:
  see the full notes in [docs/RELEASE_NOTES.md](https://github.com/Kujio/realms-of-emberfall/blob/main/docs/RELEASE_NOTES.md).
- The mounts take no notice: they neither drink from the troughs nor turn to the brush.
- The bucket and the brush appear in the groom's hand as it starts a task; it is not seen putting one down for the other.

# Realms of Emberfall 0.46.0

Talk of the town. Only the server changes: the protocol (v33), the database schema (v13), the cities' layouts and the client
are as in 0.45.0, so a 0.45.0 client connects and plays on with everything this release brings.

## Downloads

- `EmberfallSetup-0.46.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.46.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **Townsfolk talk of what they have seen.** A monster fought in the streets, a stranger the watch ordered off, a player who
  bought the last of something from a hawker's tray or a shop: townsfolk who see it happen remember it for twenty minutes.
- **News gets about.** Two stopping for a word on their rounds talk of it in place of the city's usual gossip, and the one
  who had not heard of it knows it after, and may tell it on ("They say…").
- **They tell you, too.** Hail a townsperson with news and it may tell you of it, though never the one it is about.
- A townsperson who runs indoors from a fight comes back out still full of it.

## Known limitations

- The Known limitations of earlier releases still apply, except those a later release lists as fixed:
  see the full notes in [docs/RELEASE_NOTES.md](https://github.com/Kujio/realms-of-emberfall/blob/main/docs/RELEASE_NOTES.md).
- A townsperson remembers only the latest thing it saw or heard; older news gives way to newer.
- Only townsfolk on rounds see and pass on news; guards, hawkers and shopkeepers keep it to themselves.

# Realms of Emberfall 0.45.0

A word in passing. The protocol (v33), the database schema (v13) and the cities' layouts are unchanged: a 0.44.0 client
connects and plays as before, and hears townsfolk talk, though they stand still as they do it rather than gesture, and
the bubbles of two talking face to face may cover each other.

## Downloads

- `EmberfallSetup-0.45.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.45.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **Townsfolk stop for a word.** Two townsfolk who meet on their rounds, or see each other across the square, may stop:
  one walks over, they stand face to face, greet each other, pass on a piece of city news and its answer, say goodbye and
  go on their way. Each city's folk and traders have their own greetings, news and farewells.
- **Speakers nod and gesture.** Whoever says a line, townsfolk or player, nods as it talks and, with a hand free, lifts it
  out in front; one carrying something only nods.
- **Bubbles no longer cover each other.** Where a farther speaker's bubble would cover a nearer one's, it goes up above it.
- **A hail comes first.** Hail a townsperson in the middle of a talk and it breaks off to answer you; the other goes on.
- In Cragmouth the townsman and the farmhand now walk out along the main road, where they meet.

## Known limitations

- The Known limitations of earlier releases still apply, except those a later release lists as fixed:
  see the full notes in [docs/RELEASE_NOTES.md](https://github.com/Kujio/realms-of-emberfall/blob/main/docs/RELEASE_NOTES.md).
- Townsfolk talk only with townsfolk on rounds; hawkers, guards and shopkeepers keep to their work.
- What they talk about is the city's news in general, not what has just happened in it.

# Realms of Emberfall 0.44.0

At the tray. The protocol (v33), the database schema (v13) and the cities' layouts are unchanged: a 0.43.0 client
connects and plays as before, and sees what townsfolk buy, though it draws it hugged to the chest rather than held in
both hands.

## Downloads

- `EmberfallSetup-0.44.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.44.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **Townsfolk shop at the hawker's tray.** A townsperson with empty hands who sees the city's hawker near a stop on its
  round, or passes close by, may walk over and ask for one of the day's goods by name. The hawker stops, turns to them
  and hands it over with a word, and they go on their way holding it, and put it away at their next stop.
- **They buy what there is plenty of.** A townsperson takes one from a line with more than one left, never the last, so
  the tray is never sold out by them. What they take comes back with the hawker's restock, as for a player.
- **The hawkers walk where the people are.** Each city's hawker now takes a longer round that passes the other
  townsfolk's stops.

## Known limitations

- The Known limitations of earlier releases still apply, except those a later release lists as fixed:
  see the full notes in [docs/RELEASE_NOTES.md](https://github.com/Kujio/realms-of-emberfall/blob/main/docs/RELEASE_NOTES.md).
- Townsfolk buy only from the hawkers, not from the shops, and pay nothing that anyone can see.

# Realms of Emberfall 0.43.0

At the rail, by the fire. The protocol (v33) and the database schema (v13) are unchanged, but the three starting cities'
layouts are not: a 0.42.0 client still connects to a 0.43.0 server, but in those cities it says its copy differs and asks
to be updated. Until it is, it does not draw the pens, stutters against them, and shows the mounts in them without tack.

## Downloads

- `EmberfallSetup-0.43.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.43.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **See a mount before you buy it.** Beside the stablemaster outside each starting city is a pen with the four mounts they sell,
  saddled and tied to the rail. Target one and press T to hear how fast it runs, what level it wants and what it
  costs you, and to see the stablemaster's goods.
- **Campfires keep the hours.** By day a camp's fire is embers and a thread of smoke. At dusk whoever has the watch
  builds it up, with a word about it, and it burns bright till morning: look for the smoke by day and the glow by night.
- **Stablemasters face the road.** They had their backs to their customers.

## Known limitations

- The Known limitations of earlier releases still apply, except those a later release lists as fixed:
  see the full notes in [docs/RELEASE_NOTES.md](https://github.com/Kujio/realms-of-emberfall/blob/main/docs/RELEASE_NOTES.md).
- The mounts at the rail are there to be seen: buying one does not take it from the pen.

# Realms of Emberfall 0.42.0

Tack and trays. The protocol is now v33: what a hawker has for sale is told with the hawker, so a 0.41.0 or older client
is asked to update before it can log in to a 0.42.0 server. The database schema is unchanged (v13).

## Downloads

- `EmberfallSetup-0.42.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.42.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **Stirrups.** Every saddle has them, on straps that lie over the saddle cloth, and riders keep their feet in them at
  any pace.
- **A mount you won looks it.** The four that bosses drop and a quest gives wear fine tack: a gilt and padded saddle,
  dark leather, gold stirrups and bit, and a cloth with a gold fringe. The four the stablemasters sell have plain brown
  leather, iron stirrups and a corded hem.
- **See what a hawker sells before you ask.** The day's four goods lie on the tray, each with a look of its own: books in
  their craft's colour, heaped ore and gems, bottles, hides, a pendant on its stand. Buy the last of something and its place is bare.

## Known limitations

- The Known limitations of earlier releases still apply, except those a later release lists as fixed:
  see the full notes in [docs/RELEASE_NOTES.md](https://github.com/Kujio/realms-of-emberfall/blob/main/docs/RELEASE_NOTES.md).
- The goods on a tray are there to be seen: talk to the hawker to buy. (0.40.0's note that the tray always shows the
  same goods is fixed.)

# Realms of Emberfall 0.41.0

Put to use. The protocol is now v32: the message that says what lies by a camp's fire also says whether the fire burns
high, and carries the loads set down in the cities, so a 0.40.0 or older client is asked to update before it can log in
to a 0.41.0 server. The database schema is unchanged (v13).

## Downloads

- `EmberfallSetup-0.41.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.41.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **Camps use what they bring home.** Every minute or two someone by the fire gets up and puts one of the piles to use,
  with a word about it. The pile is one the smaller for it.
- **They feed the fire.** Brigands, skulks and cultists carry a log from the woodpile (or a sack of offerings) to the
  fire, which then burns high for two minutes: taller flames and a wider light.
- **They work.** Game, fish, reeds and the skulks' sacks are bent over with both hands and used up.
- **Giants sit on their rocks,** feet on the ground and hands on their knees, and leave the rock there for the next.
- **A load set down stays down.** What a porter or anyone else in the cities puts down lies by the stop for a few
  minutes, until they come by again and take it up or it is taken in. A load dropped in a fright lies where it fell.

## Known limitations

- The Known limitations of earlier releases still apply, except those a later release lists as fixed:
  see the full notes in [docs/RELEASE_NOTES.md](https://github.com/Kujio/realms-of-emberfall/blob/main/docs/RELEASE_NOTES.md).
- A pile by the fire and a load in the street are there to be seen: players cannot take them, and walk through them.
  (0.40.0's note that a load set down is gone is fixed.)

# Realms of Emberfall 0.40.0

Trays and loads. The protocol stays v31 and the database schema v13, so a 0.39.0 client works with a 0.40.0 server;
it just does not draw the new loads.

## Downloads

- `EmberfallSetup-0.40.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.40.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **The hawkers have their trays.** Jory, Linnet and Tibb walk their cities with a tray of goods held out in front of
  them: bottles, folded cloth, a little chest, trinkets.
- **The porters have something to carry.** They take up a crate, a keg, a sack or a stack of parcels at one stop of
  their round and set it down at the next, now and then with a word about the weight. Sometimes they walk empty-handed.
- **So does the rest of the town.** Merchants carry parcels and crates, farmhands a basket of food or a sack, gardeners
  a flowering pot or a bundle of reeds, the townspeople firewood, kegs, baskets and parcels.
- **A fight sends it all flying.** A townsperson running from a fight drops the load; a hawker hangs on to the tray.

## Known limitations

- The Known limitations of earlier releases still apply, except those a later release lists as fixed:
  see the full notes in [docs/RELEASE_NOTES.md](https://github.com/Kujio/realms-of-emberfall/blob/main/docs/RELEASE_NOTES.md).
- What is on a hawker's tray is always drawn the same, whatever is for sale that day. A load that is set down is gone:
  it does not stay on the ground. (0.39.0's note that a hawker's tray is not drawn is fixed.)

# Realms of Emberfall 0.39.0

Wares and errands. The protocol stays v31 and the database schema v13, so a 0.38.0 client works with a 0.39.0 server;
it just shows the new townsfolk without their titles.

## Downloads

- `EmberfallSetup-0.39.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.39.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **Hawkers.** Each starting city has a hawker who walks the streets by day with a tray of goods no shop sells: Jory
  Pepperday in Emberhold, Linnet Hazelwick in Thornwood and Tibb Hobnail in Cragmouth. Talk to them (T) to see the
  tray. There are four things on it, a few of each, and different ones every game day (a day is 72 minutes). They
  stand still while you deal, call out what they have, and buy what you sell.
- **Porters.** Bram Tolliver, Osric Barrowby and Greta Stonehaul carry things about their cities by day and have work
  to share: a round of the city's provisioner, bank and soulbinder for a brand-new character, and then parcels
  stolen on the road outside (level 4). Six new quests.
- **Errands to people with jobs.** A quest can now send you to a merchant, a banker or a soulbinder. Talk to them as
  usual: they say their piece and open their window.
- **Easy to spot.** Hawkers and porters have a title under their name and show on the maps as other NPCs do.

## Known limitations

- The Known limitations of earlier releases still apply, except those a later release lists as fixed:
  see the full notes in [docs/RELEASE_NOTES.md](https://github.com/Kujio/realms-of-emberfall/blob/main/docs/RELEASE_NOTES.md).
- Hawkers and porters are indoors from dusk to dawn, so a porter's quest can only be handed in by day (the journal
  says so). A hawker's tray is not drawn in their hands.

# Realms of Emberfall 0.38.0

Saddle and reins. Client only: the protocol stays v31 and the database schema v13, so a 0.37.0 client and server work
with 0.38.0 ones.

## Downloads

- `EmberfallSetup-0.38.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.38.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **Saddled up.** Every mount now wears a saddle on a hemmed cloth of its own colour, cut to its back, and (all but
  the tarantula, whose legs leave no room for one) a girth round its body. A small rider gets a small saddle.
- **Reins in hand.** Reins run from a noseband (or, on a beetle or a tarantula, from the sides of its head) past the
  neck to the rider's hands, and follow both as the mount runs. They are let go when you get off or feign death.
- **Firmly seated.** At a run, riders hovered up to a hand's breadth over a beetle's back, and a little over an ember
  hound's, a dragonling's and a tarantula's. They now stay in the saddle on every mount.
- **Legs over a broad back.** On a boar or a beetle the rider's legs now go out over its sides, instead of down inside it.

## Known limitations

- The Known limitations of earlier releases still apply, except those a later release lists as fixed:
  see the full notes in [docs/RELEASE_NOTES.md](https://github.com/Kujio/realms-of-emberfall/blob/main/docs/RELEASE_NOTES.md).
- There are no stirrups. A thorn boar's bristles stick out through its saddle cloth, and a mount's cloth does not bend
  with its body, so a hip may show through it for a moment at a run.

# Realms of Emberfall 0.37.0

Left by the fire. The protocol is now v31: a new CampStock message says what lies by a camp's fire, so a 0.36.0 or
older client is asked to update before it can log in to a 0.37.0 server. The database schema is unchanged (v13).

## Downloads

- `EmberfallSetup-0.37.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.37.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **What is brought home stays a while.** A find set down by a camp's fire is now left there: a woodpile, a deer
  hung on a frame to cure, a rack of drying fish, a full sack, a sheaf of reeds stood on end, or, by the giants'
  fire, a rock rolled up to sit on (and their deer hung larger).
- **Piles that grow.** Each kind of find has its own pile on a ring just past the bedrolls; a second armful of
  firewood lengthens the woodpile, up to three of a kind. Up to three kinds lie by a fire at once.
- **And go in time.** Each find lies there for eight to fifteen minutes (used up, eaten, burnt), so a busy camp's
  piles come and go through the day. They stay through the night, and even after the camp is struck down.

## Known limitations

- The Known limitations of earlier releases still apply, except those a later release lists as fixed:
  see the full notes in [docs/RELEASE_NOTES.md](https://github.com/Kujio/realms-of-emberfall/blob/main/docs/RELEASE_NOTES.md).
- The piles are only to look at: they cannot be looted or taken, and nothing walks round them (camp members and
  players pass through, as through the bedrolls).
- A camp's piles start bare whenever the server starts, or when a zone nobody has been in for a while wakes up.

# Realms of Emberfall 0.36.0

Brought home. The protocol is now v30: a mob's spawn and EntityEquipment now say what it carries, so a 0.35.0 or
older client is asked to update before it can log in to a 0.36.0 server. The database schema is unchanged (v13).

## Downloads

- `EmberfallSetup-0.36.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.36.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **Errands bring something home.** A wild camp's member back from a day errand now carries what it went for
  in both arms: an armful of firewood, a deer from the snares, a string of fish, a bundle of reeds, a full sack,
  or, for the giants, a good sitting rock. Each camp people has its own finds.
- **Set down with a word.** Back at the fire it sets its find down and says so in its own voice.
- **Dropped when it matters.** A member set on while carrying drops its load to fight, and nightfall calls it
  in empty-handed.

## Known limitations

- The Known limitations of earlier releases still apply, except those a later release lists as fixed:
  see the full notes in [docs/RELEASE_NOTES.md](https://github.com/Kujio/realms-of-emberfall/blob/main/docs/RELEASE_NOTES.md).
- A find set down by the fire is not left lying there; it is gone once put down (fixed in 0.37.0).
- Finds are only seen being carried; they cannot be looted or taken.

# Realms of Emberfall 0.35.0

In the saddle. Client only: the protocol stays v29 and the database schema v13, so a 0.34.0 client and server work
with 0.35.0 ones either way round.

## Downloads

- `EmberfallSetup-0.35.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.35.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **Riding with the stride.** A rider now rises and falls with the mount under them, measured from the
  mount's own back as it runs, instead of sitting still on a moving animal.
- **Leaning in.** At speed, riders lean forward into the ride; when the mount stops, they sit up again.
- **Hands on the reins.** Riders hold their hands in front of them over the mount's neck instead of resting
  them on their lap.

## Known limitations

- The Known limitations of earlier releases still apply, except those a later release lists as fixed:
  see the full notes in [docs/RELEASE_NOTES.md](https://github.com/Kujio/realms-of-emberfall/blob/main/docs/RELEASE_NOTES.md).
- There are no reins or saddle drawn: the hands hold where the reins would be (fixed in 0.38.0).
- Rigs without the usual bone names (none of the playable races) keep the plain sitting pose.

# Realms of Emberfall 0.34.0

Camps go about their day. Server rules and content only: the protocol stays v29 and the database schema v13, so
a 0.33.0 (or 0.32.0) client connects to a 0.34.0 server as it is.

## Downloads

- `EmberfallSetup-0.34.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.34.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **Errands by day.** Every minute or two, one member of a wild camp (brigands, skulks, mirefolk, the Ashen Cult
  or the giant clans) sets out from the fire, saying where it is going in its own voice: to check the snares,
  fetch wood, empty the eel-pots, gather kindling, catch something to eat. It walks 18 to 32 metres out, lingers
  there a while and walks back. The one keeping watch never goes, and someone always stays by the fire.
- **A chance to catch one alone.** Out there, the errand-goer is on its own: pull it away from the camp, and the
  fight is measured from where it began, so it does not run back to the fire mid-fight. Once the fight is over it
  walks home.
- **Called home.** A cry from the camp sends an errand-goer straight back, and at nightfall it heads home and
  turns in at its seat round the fire.

## Known limitations

- The Known limitations of earlier releases still apply, except those a later release lists as fixed:
  see the full notes in [docs/RELEASE_NOTES.md](https://github.com/Kujio/realms-of-emberfall/blob/main/docs/RELEASE_NOTES.md).
- An errand is a walk out and back: the errand-goer carries nothing home, and lingering it simply stands.
- A camp too far off to hear does not hear its errand-goer's cry: one set on out there fights alone (unless
  its kin assist as before), and the camp does not stay up for it.

# Realms of Emberfall 0.33.0

Guards warn you off. Server rules and content only: the protocol stays v29 and the database schema v13, so a
0.32.0 client connects to a 0.33.0 server as it is (and gets the warnings).

## Downloads

- `EmberfallSetup-0.33.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.33.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **A warning first.** A city's guards no longer cut down on sight someone the city merely threatens (who
  "glares at you threateningly" when you consider them). The first guard to see you orders you off in its own
  words, over its head and in your chat, and you are told how long you have: 8 seconds to get out of the
  guards' sight. Leave, and nobody comes after you.
- **One warning.** Stay, and any guard of that city who still sees you when the time is up attacks. The warning
  holds for every guard of the city, and for a minute after: come back sooner and they attack without another
  word. Someone the city scowls at (worse than threatening) is attacked at once, as before.

## Known limitations

- The Known limitations of earlier releases still apply, except those a later release lists as fixed:
  see the full notes in [docs/RELEASE_NOTES.md](https://github.com/Kujio/realms-of-emberfall/blob/main/docs/RELEASE_NOTES.md).
- Only guards warn: a city's other members (its traders and townsfolk) never attack anyone, and the wild
  peoples' camps attack on sight as before.
- The warning is remembered per zone: leaving the zone and coming back starts afresh.

# Realms of Emberfall 0.32.0

Wild camps. The protocol is now v29: the world's camps moved trees and set up tents and fires that an older
client does not have, so a 0.31.0 or older client is asked to update before it can log in to a 0.32.0 server.
The database schema is unchanged (v13): a 0.32.0 server opens a v13 database as it is, and migrates an older one
forward on startup as before.

## Downloads

- `EmberfallSetup-0.32.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.32.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **Camps you can see from afar.** The camps of the wilds' own peoples (brigands, skulks, the mirefolk, the
  Ashen Cult and the giant clans) now have a fire at their middle, bedrolls round it and a tent or two, in
  64 camps across 13 zones. Camps of beasts and the dead are as they were.
- **They sleep at night.** After dusk all but one member of such a camp turn in and sleep on their bedrolls
  round the fire; the one left keeps watch. A sleeper notices you only when you come within 40% of the
  distance it would spot you awake, so a careful player can slip past a sleeping camp. By day they are up and
  about as before.
- **They talk.** Each people has a voice of its own: walk near a camp (within 25 m) and you may hear them over
  their fire, or, at night, the one on watch. Anyone who spots you cries out, and the whole camp is awake for
  half a minute. T on one of them gets a glare, or "is asleep".

## Known limitations

- The Known limitations of earlier releases still apply, except those a later release lists as fixed:
  see the full notes in [docs/RELEASE_NOTES.md](https://github.com/Kujio/realms-of-emberfall/blob/main/docs/RELEASE_NOTES.md).
- A camp's members keep to their camp by day as they always did; they do not go off hunting or foraging.
- Camps close to a road or river keep their old look (no fire or tents) and do not sleep.

# Realms of Emberfall 0.31.0

Speech bubbles. The protocol is now v28: a 0.30.0 or older client is asked to update before it can log in to a
0.31.0 server. The database schema is unchanged (v13): a 0.31.0 server opens a v13 database as it is, and
migrates an older one forward on startup as before.

## Downloads

- `EmberfallSetup-0.31.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.31.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **Words over heads.** What someone says, shouts or emotes floats over their head for a few seconds, as
  well as going to the chat window: other players, townsfolk and the watch, quest givers, trainers and
  merchants, pets, and you. In a market full of townsfolk with the same name, you can now see which one
  spoke.
- Up to three lines show over each speaker, the newest at the bottom, and fade out after 4-10 seconds
  depending on length. A say shows within 45 m and a shout within 80 m; an emote is heard within the server's
  emote radius (30 m by default), and its bubble stays up while you are within 45 m. When someone has lines of
  both kinds up, the farthest-reaching one sets the range for all of them: a shout keeps an emote under it in
  view past 45 m. Indoors, where fewer others are sent to you (60 m), a far shout may reach the chat window
  with no bubble.
- Bubbles can be switched off under Settings, Video ("Speech bubbles").

## Fixed

- 0.30.0's "barks show in the chat window only": townsfolk's and the watch's lines now float over whoever
  said them too.

## Known limitations

- The Known limitations of earlier releases still apply, except those a later release lists as fixed:
  see the full notes in [docs/RELEASE_NOTES.md](https://github.com/Kujio/realms-of-emberfall/blob/main/docs/RELEASE_NOTES.md).
- Out-of-character, tell, group, guild and raid lines show in the chat window only.
- A speaker you cannot see (hidden, sneaking, or farther off than your graphics quality draws characters)
  shows no bubble; the line is still in the chat window.

# Realms of Emberfall 0.30.0

Townsfolk barks. The protocol (v27) and the database (schema v13) are unchanged, so 0.29.0 clients connect to a
0.30.0 server as they are; update to hail townsfolk and guards with T.

## Downloads

- `EmberfallSetup-0.30.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.30.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **The cities talk.** Townsfolk and the watch say a line now and then when you are near: gossip and the
  news of the roads by day, wares cried in the market, the watch's word at night, and grumbles on the way
  home. Each city has its own voices.
- **Hail them.** Target a townsperson or a guard and press T (or the Talk button): they turn to you, answer
  (often by name) and stand a moment before going on.
- **Fights empty the streets.** When a fight breaks out nearby, townsfolk cry out for the watch and run home
  to hide, and come back out a while after it is over. Guards within call come running, even from beyond
  their own sight.

## Known limitations

- The Known limitations of earlier releases still apply, except those a later release lists as fixed:
  see the full notes in [docs/RELEASE_NOTES.md](https://github.com/Kujio/realms-of-emberfall/blob/main/docs/RELEASE_NOTES.md).
- Barks show in the chat window only; there are no speech bubbles over the speaker yet.
- With a 0.29.0 client, T on a townsperson still says they have nothing to say.

# Realms of Emberfall 0.29.0

City life. The protocol (v27) and the database (schema v13) are unchanged, so 0.28.0 clients connect to a
0.29.0 server as they are; update to see townsfolk in their own name colour and to have Tab pass them by.

## Downloads

- `EmberfallSetup-0.29.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.29.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **The watch on its rounds.** In Emberhold, Thornwood and Cragmouth guards now walk the city wall (or its
  edge) and the market streets, while the pair at the gate keeps its post. A night watch comes out at dusk.
- **Townsfolk.** Seven townsfolk in each city (a townsman, a townswoman, a farmhand, a gardener, a merchant,
  a porter and a hawker) run their errands by day, stopping a while at each, and walk home and go indoors at
  night. They are never fought: swings, spells and pets pass them by, and they con white.
- **Routes for content.** A spawn's patrol may now be a route of waypoints (round a loop or out and back,
  resting at every stop or not), and a spawn's `hours` puts its group out by day, by night or always. Routes
  are checked against walls and props when the server loads.

## Known limitations

- The Known limitations of earlier releases still apply, except those a later release lists as fixed:
  see the full notes in [docs/RELEASE_NOTES.md](https://github.com/Kujio/realms-of-emberfall/blob/main/docs/RELEASE_NOTES.md).
- Townsfolk do not talk or react to fights; going indoors is vanishing at the doorstep.
- Clients older than 0.29.0 draw townsfolk with a monster's name colour and Tab to them (attacks are refused).

# Realms of Emberfall 0.28.0

Riding and travel forms. The protocol (v27) and the database (schema v13) are unchanged, so 0.27.0 clients
connect to a 0.28.0 server as they are; update to see riders astride and to read the new spells and mounts.

## Downloads

- `EmberfallSetup-0.28.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.28.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **Riding astride.** Riders sit with a leg down each side of the mount instead of on an invisible chair,
  and getting on or off is a hop into or out of the saddle.
- **Travel forms.** Druids (Thornhide Form at 18, Greypelt Form at 40) and Shamans (Ghostpelt Form at 20,
  Rimepelt Form at 42) take a beast's shape and run at mount speed. Forms keep a mount's rules: outdoors
  only, and a fight, sitting down or entering a dungeon ends them. Cast the form again to return to your own
  shape.
- **Mounts to find.** The Cinderhound Collar (the Cinder Foreman), the Gloomweaver Saddle (the Root Mother)
  and the Obsidian Carapace Bridle (the Emberwyrm) are rare drops, each faster than the mount sold at its level (50%, 60% and 75%; the fastest sold is 65%). Outrider Vashti
  on the Shattered Steppe gives the Steppe Drakeling Harness for a two-quest chain from level 32.
- **Road patrols.** Raiders (or the land's own beasts) walk stretches of the roads in every zone past the
  starter lands. Roads are faster, not safe.
- **Where to get the new client.** A server that turns away an out-of-date client now says where to get the
  new one, and the login screen offers that link as a button. Servers set it with `client_download_url`
  (`EMBERFALL_CLIENT_DOWNLOAD_URL`); it defaults to this project's releases page.

## Known limitations

- The Known limitations of earlier releases still apply, except those a later release lists as fixed:
  see the full notes in [docs/RELEASE_NOTES.md](https://github.com/Kujio/realms-of-emberfall/blob/main/docs/RELEASE_NOTES.md).
- A rider's upper body is the sitting pose, and their legs do not move with the mount's stride.
- Clients older than 0.28.0 seat riders the old way, draw the Gloomweaver spider too small, and draw the
  Obsidian Carapace beetle as a placeholder shape (they do not have its model).

# Realms of Emberfall 0.27.0

Players' real addresses behind a relay. A server-side change: the protocol (v27) and the database (schema
v13) are unchanged, so 0.26.0 clients connect to a 0.27.0 server as they are.

## Downloads

- `EmberfallSetup-0.27.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.27.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **Running behind a relay.** A server without a public address can sit behind a small VPS running nginx,
  which relays the game and login ports to it. With nginx's `proxy_protocol on` and the VPS's address in
  the new `trusted_proxies` setting (`EMBERFALL_TRUSTED_PROXIES`), the server sees each player's own
  address instead of the VPS's: the login limits, the failed-login backoff and the logs work as they do for
  a server players reach directly, and the relay keeps the per-address limit on game connections. Only
  the listed relays may name an address. A ready-made
  nginx config is in `deploy/nginx/emberfall-stream.conf`; docs/DEPLOY.md, "Behind a relay", walks
  through it.

## Upgrading a server behind a relay

Turn the two ends on together: make sure the relay limits game connections per address (the
`limit_conn_zone` lines and the game port's `limit_conn` in `deploy/nginx/emberfall-stream.conf`: the
server leaves that limit to a trusted relay), set `EMBERFALL_TRUSTED_PROXIES` and restart the server, then
add `proxy_protocol on;` to both nginx servers and reload nginx. A server that trusts the relay closes logins
that arrive without a header, and a server that does not trust it cannot read one. Once both are on, the
raised per-address limits a relay needed before can go back to their defaults.

## Known limitations

- The Known limitations of earlier releases still apply, except those a later release lists as fixed:
  see the full notes in [docs/RELEASE_NOTES.md](https://github.com/Kujio/realms-of-emberfall/blob/main/docs/RELEASE_NOTES.md).
- Relays are listed by address, not by range (`10.0.0.1`, not `10.0.0.0/24`).
- The game's UDP traffic can come only through IPv4 relays (ENet is IPv4 only); logins accept either.
- The address on a relayed game connection is the one the relay's first datagram named. If that datagram
  is lost, the connection shows the relay's address, and a player who arranges the loss can put another
  address in the logs (only there: the login's address and limits come from the reliable TCP header).

# Realms of Emberfall 0.26.0

Roads that matter. The protocol is now v27: a 0.25.0 or older client is asked to update before it can log
in to a 0.26.0 server. The database (schema v13) is unchanged, so a 0.26.0 server opens an older one as it
is.

## Downloads

- `EmberfallSetup-0.26.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.26.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **Roads are faster.** On a road, a path or a city street you run a quarter faster, as long as you are
  not fighting or sneaking. The server checks it, so it works the same for everyone.
- **Mounts.** A stablemaster stands by the road outside each city's gate and sells four mounts: a
  bristleback boar from level 10 (30% faster), a duskrunner wolf from 25 (45%), a frostmane wolf from 35
  (55%) and a stagshell beetle from 45 (65%). Click one in your bags to call it (3 seconds), and click again
  to get off.
- **When you ride.** Mounts are for the open world. You cannot call one in a dungeon or during a fight.
  You get off when a fight starts, when you sit down, or when you enter a dungeon. A mount and a run-speed
  spell do not add up: the faster of the two counts. A snare still slows you on a mount.
- **Everyone sees you ride.** Other players see you on your mount, which runs under you.
- **Pets keep up.** A pet following you now matches your pace, mounted or on a road.

## Known limitations

- The Known limitations of earlier releases still apply, except those a later release lists as fixed:
  see the full notes in [docs/RELEASE_NOTES.md](https://github.com/Kujio/realms-of-emberfall/blob/main/docs/RELEASE_NOTES.md).
- Riders use the sitting pose: on some mounts their legs pass into its body.
- There is no mounting or dismounting animation; the mount simply appears or disappears.
- Monsters do not run faster on roads.

# Realms of Emberfall 0.25.0

Dungeon ceilings. The protocol (v26), the database (schema v13) and the dungeon layouts are unchanged: a
0.25.0 client plays on a 0.23.0 or 0.24.0 server and the other way round.

## Downloads

- `EmberfallSetup-0.25.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.25.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **Dungeons have ceilings.** Every room and corridor is roofed at the top of its walls. Crypts, ruins,
  temples and the citadel have stone ribs across the rooms, the mine has a plank ceiling on timber beams,
  and the caves and the dragon's lair have rough rock hung with stalactites.
- **The columns hold it up.** Columns now rise to meet the ceiling: stone capitals, timber bolsters and rock
  that flares into the roof.
- **The camera stays under the roof.** Zoomed far out or looking steeply down, the camera moves in until it
  fits under the ceiling. A stalactite between the camera and you fades out, like a column.
- **Spells from the sky start under it.** Lightning and falling meteors drop from just below a dungeon's
  ceiling, not from the open sky above it.
- **Even light on the dungeon's dressing.** Arches, columns and other fittings are now lit by the lights
  near them, as the floors and walls have been since 0.24.0.

## Known limitations

- The Known limitations of earlier releases still apply, except those a later release lists as fixed:
  see the full notes in [docs/RELEASE_NOTES.md](https://github.com/Kujio/realms-of-emberfall/blob/main/docs/RELEASE_NOTES.md).
- In a dungeon the camera can no longer look down on a room from high above: it stays under the ceiling.
- The ceiling is flat at the walls' height in every room, large or small. There are no vaults or domes.

# Realms of Emberfall 0.24.0

Dungeon camera and light. The protocol (v26), the database (schema v13) and the dungeon layouts are unchanged
since 0.23.0. 0.23.0 was not released on its own, so this release also brings its dungeon rooms (see its
notes below): a 0.22.0 or older client still connects to a 0.24.0 server, but in a dungeon it says its copy
differs and asks to be updated.

## Downloads

- `EmberfallSetup-0.24.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.24.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **You can always see yourself in a dungeon.** A column, a wall corner or an arch between the camera and
  you fades out around you, and comes back as you move on.
- **The camera stays in the room.** In a dungeon it no longer sits inside the wall behind you: it moves in
  short of the wall and drifts back out when there is room again.
- **Dungeon light reaches the floor.** Each room's brazier now lights the floor and walls around it. In
  bigger dungeons, many rooms had no light from theirs at all.
- **Lit columns.** Columns carry the dungeon's own lights: torches, lanterns, violet crystals, glowing
  mushrooms or embers. The four in the boss room, and a light hung over the dais, light the dais, the
  boss and whoever stands on it.

## Known limitations

- The Known limitations of earlier releases still apply, except those a later release lists as fixed:
  see the full notes in [docs/RELEASE_NOTES.md](https://github.com/Kujio/realms-of-emberfall/blob/main/docs/RELEASE_NOTES.md).
- Statues, braziers and creatures do not fade, only the dungeon's stone, timber and fittings.
- Dungeons still have no ceiling (fixed in 0.25.0).
- Apart from the dais every dungeon floor is level.

# Realms of Emberfall 0.23.0

Dungeon rooms. The protocol (v26) and the database (schema v13) are unchanged, but the dungeons' layouts
are not: a 0.22.0 or older client still connects to a 0.23.0 server, but in a dungeon it says its copy
differs and asks to be updated, and it stutters against the new columns until it is.

## Downloads

- `EmberfallSetup-0.23.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.23.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **Pillared halls.** Many of the larger rooms and every boss room have four free-standing columns: carved stone
  in the crypts, ruins, sanctum and citadel, timber props with braces in the mine, and rough rock pillars
  in the caves and the lair. They are solid. You walk around them, monsters path around them, and they
  block line of sight, so you can pull a monster around one or step behind one to break a caster's view.
- **Alcoves.** Niches a few metres deep are cut into room walls, under an arch, a timber frame or a rock
  lintel, each with a statue on a pedestal: angels and headstones in the crypts, braziers and angels in the
  sanctum, broken columns in the ruins, crystals in the citadel, lanterns in the mine, toadstools in the
  caves and dragon skulls in the lair. The statues are solid too.
- **A dais in the boss room.** Seven of the ten final chambers have a raised round dais with a gentle
  slope up to it, and in all but the Emberwyrm's lair, the room's seal inlaid on top. The boss and anyone who climbs it stand on it.
- Each dungeon chooses how much of this it gets: the sanctum and the citadel are the most pillared, and
  the caves the least.

## Known limitations

- The Known limitations of earlier releases still apply, except those a later release lists as fixed:
  see the full notes in [docs/RELEASE_NOTES.md](https://github.com/Kujio/realms-of-emberfall/blob/main/docs/RELEASE_NOTES.md).
- Dungeons still have no ceiling, and apart from the dais every floor is level: no stairs, ramps or pits.
- The camera does not fade a column standing between it and you (fixed in 0.24.0).
- A 0.22.0 or older client finds the new dungeons differ from the server's (see above).

# Realms of Emberfall 0.22.0

Dungeon architecture. The protocol (v26) and the database (schema v13) are unchanged: a 0.22.0 client plays
on a 0.18.0 to 0.21.0 server and the other way round.

## Downloads

- `EmberfallSetup-0.22.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.22.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **Dungeons are built, not boxed.** Every doorway out of a room has an arch, and corridors have arched
  ribs. Walls get pilasters, a moulding at their foot and a cornice along the top. The crypts, the sanctum
  and the citadel have pointed arches; the sunken bastion and the stormspire have round ones, with gaps in the
  trim and pilasters where the masonry has fallen, and rubble along the walls.
- **The Cinderdeep Mines are timbered.** Posts and cap beams with braces across every doorway and along
  the tunnels, props and wall plates in the galleries, hanging lanterns and spilled rock.
- **Caves look like caves.** Rough rock buttresses, stalactites over each cave mouth and fallen stone, lit
  by glowing mushrooms in the Gloomroot Caverns and the Mirefang Hollow and by smouldering embers in the
  Emberwyrm's lair.
- **Wall lights.** Torches in the crypts, ruins and sanctum, violet crystals in the citadel, each throwing
  a flickering glow on the stone around it and the floor below.
- **A seal in the boss room.** The final chamber of most dungeons has a ring of inlaid lines in its floor,
  glowing faintly in the sanctum and the citadel.
- Corridor floors are a shade darker than the rooms', so the way between rooms reads at a glance.

## Known limitations

- The Known limitations of earlier releases still apply, except those a later release lists as fixed:
  see the full notes in [docs/RELEASE_NOTES.md](https://github.com/Kujio/realms-of-emberfall/blob/main/docs/RELEASE_NOTES.md).
- Dungeons still have no ceiling (the camera looks down into them), and every floor is level: no stairs,
  ramps or raised daises.
- The glow around a wall light is painted on the stone, not a real light: it does not light characters.

# Realms of Emberfall 0.21.0

A sound pass. The protocol (v26) and the database (schema v13) are unchanged: a 0.21.0 client plays on a
0.20.0, 0.19.0 or 0.18.0 server and the other way round.

## Downloads

- `EmberfallSetup-0.21.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.21.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **A login theme.** Strings, a harp and a flute play over the login, character select and create screens
  and the loading screen, until the zone's own music takes over.
- **Creatures have voices.** A mob growls, hisses, caws, rattles or roars as it first attacks, and cries
  out as it dies, from where it stands: the sound fades with distance and pans as you turn. Wolves,
  rats, birds, snakes, insects, giants, ogres, the undead, slimes, skeletons, golems, drakes, fire
  creatures and treants each have their own; bigger creatures sound deeper. People stay silent.
- **New ambience.** Towns (Emberhold and Cragmouth) bustle with voices, a smith's anvil, the temple bell,
  hooves and sparrows. Shores have waves and gulls, and keep their waves at night. The steppe has wind in
  the grass, a lark and grasshoppers. The badlands, the tundra and the peaks have gusting wind and a
  distant hawk, where some had a cave's echo before.
- **Snow underfoot.** Footsteps crunch in the tundra and on the peaks.

## Known limitations

- The Known limitations of earlier releases still apply, except those a later release lists as fixed:
  see the full notes in [docs/RELEASE_NOTES.md](https://github.com/Kujio/realms-of-emberfall/blob/main/docs/RELEASE_NOTES.md).
- The theme, ambiences and most new voices are synthesized; the beasts', giants', ogres', shades', slimes'
  and beetles' voices are recorded (the RPG Sound Pack).
- Player characters and humanoid mobs make no sound of their own.

# Realms of Emberfall 0.20.0

A drawn HUD to match the windows. The protocol (v26) and the database (schema v13) are unchanged: a 0.20.0
client plays on a 0.19.0 or 0.18.0 server and the other way round.

## Downloads

- `EmberfallSetup-0.20.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.20.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **Unit frames.** Your frame, your target's and your pet's sit in bronze frames. Names are in the game's
  lettering, and a jewel beside your target's name glows in its con colour.
- **Bars.** Health, mana, endurance, experience, casting and your group's bars are sunken troughs with a
  glossy fill. The experience bar is marked in tenths.
- **The hotbar** sits in a framed tray. Each slot is a bronze socket that glows while auto-attack is on,
  and a cooldown now unwinds clockwise from the top instead of draining downwards.
- **Spell gems** are round bronze sockets ringed in their school's colour, with a round recast sweep.
- **The chat window** is framed, and tabs everywhere (chat, settings, journal, map) are drawn.
- **The minimap** has a bronze bezel with north marked at the top.

## Known limitations

- The Known limitations of earlier releases still apply, except those a later release lists as fixed:
  see the full notes in [docs/RELEASE_NOTES.md](https://github.com/Kujio/realms-of-emberfall/blob/main/docs/RELEASE_NOTES.md).
- Buff and debuff icons keep their flat coloured rims (blue for help, red for harm).

# Realms of Emberfall 0.19.0

A new look for the login, the loading screen and every window. The protocol (v26) and the database
(schema v13) are unchanged: a 0.19.0 client plays on a 0.18.0 server and the other way round.

## Downloads

- `EmberfallSetup-0.19.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.19.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **The login.** "Realms of Emberfall" in the game's own lettering over a dusk scene: a smoking volcano,
  the hill city of Emberhold with its windows lit, mist drifting through the valley and embers rising from
  the crater and the city's forge. The scene drifts gently and leans as you move the mouse.
- **A display font.** Titles, names and window headings use carved Roman capitals.
- **Framed windows.** Windows, panels, buttons, text fields and tooltips have bronze-and-gold frames with
  garnet studs. The game's theme now reaches every screen and the HUD: until now most of it drew Godot's
  default look.
- **The loading screen** names the zone you are entering, what kind of place it is and its levels, with a
  turning rune circle and a tip. The banner when you arrive matches it.

## Known limitations

- The Known limitations of earlier releases still apply, except those a later release lists as fixed:
  see the full notes in [docs/RELEASE_NOTES.md](https://github.com/Kujio/realms-of-emberfall/blob/main/docs/RELEASE_NOTES.md).
- The display font has no accented letters; they are drawn in the default font.

# Realms of Emberfall 0.18.0

Roads, rivers and waystones. The protocol is now v26: a 0.18.0 client needs a 0.18.0 server. The database
(schema v13) is unchanged.

## Downloads

- `EmberfallSetup-0.18.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.18.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **Roads.** Dirt tracks run from every gateway to the heart of each zone and on to its dungeons, rings and
  camps, in each land's own colours: pale earth in the pinewoods, sand in the badlands and the peaks,
  cinder in the wastes, trodden slush in the tundra. The three cities have cobbled streets and plazas from
  the gate to the market, the waystone and the docks.
- **Rivers.** The Emberglade, Briarwatch Wood, Hollowpine Forest and the Shattered Steppe have rivers
  that run through real channels, with flowing water, foam along the banks and muddy shores. You can wade
  in them, or cross on the timber bridges wherever a road meets one.
- **Gateways.** Where a road leaves a zone it passes under a stone gateway carved with glowing runes,
  with a signpost naming where it leads. The edge of a zone shimmers with a veil of light.
- **Waystones.** The cities' waystones are now carved monoliths with a glowing crystal.

## Known limitations

- The Known limitations of earlier releases still apply, except those a later release lists as fixed:
  see the full notes in [docs/RELEASE_NOTES.md](https://github.com/Kujio/realms-of-emberfall/blob/main/docs/RELEASE_NOTES.md).
- Roads are for looks and finding your way: walking on one is no faster.
- Rivers are level water: there are no waterfalls yet.

# Realms of Emberfall 0.17.0

Day turns to night, and the weather turns with it. The protocol is now v25: a 0.17.0 client needs a 0.17.0
server. The database (schema v13) is unchanged.

## Downloads

- `EmberfallSetup-0.17.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.17.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **Day and night.** The world keeps one clock for everyone: a game day lasts 72 minutes. The sun rises in
  the east and sets in the west through golden mornings and red evenings; at night the moon lights the land
  in blue, the stars come out, and the lamps and braziers of the towns glow brighter. Night has its own
  ambience of crickets.
- **Weather.** Each zone has a climate: meadows see rain and passing storms, the tundra snow and blizzards,
  marshes mist, the ashlands falling ash. Rain streaks past, snow and ash drift down, storms flash with
  lightning and thunder, and each has its own sound. Weather changes every few hours and fades in.
- **/time** tells the time, the day and the weather where you stand.
- **For GMs:** `/gm time H[:MM]` moves the clock forward, `/gm weather KIND [0-100]` sets this zone's
  weather, and `/gm weather auto` lets it change again.

## Known limitations

- The Known limitations of earlier releases still apply, except those a later release lists as fixed:
  see the full notes in [docs/RELEASE_NOTES.md](https://github.com/Kujio/realms-of-emberfall/blob/main/docs/RELEASE_NOTES.md).
- Rain does not splash or wet the ground, and lightning lights the world without a visible bolt.
- Weather is only for looks: it does not slow you or shorten your sight.

# Realms of Emberfall 0.16.0

Spells that burn, freeze and crackle, and sound like it. The protocol (v24) and the database (schema v13)
are the same as 0.14.0, so a 0.14.0 or 0.15.0 server works with this client.

## Downloads

- `EmberfallSetup-0.16.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.16.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **Spell effects drawn with sprites.** Fire bursts into flickering flames that burn from yellow to red,
  poisons and diseases hang as billowing smoke, cold spells scatter turning ice crystals, holy spells and
  heals flash with rays of light, and other magic glints. Bolts fly as glowing orbs trailing their element.
- **Lightning looks like lightning.** Call Lightning strikes as a drawn, branching bolt that flickers.
- **Rune circles.** An area spell lays a circle of runes on the ground whose radius is exactly its reach.
- **A sound for every school.** Each school has its own cast and impact sound: a warm chord and a bell for
  spells of no school (heals and wards swell with the chord as you cast them; heals still land with their own
  sound), an arcane hum and a zap, a roar of flame and a whoomp, chimes and shattering
  ice, bubbles and a hiss, a low drone and a squelch. Lightning thunders, smites ring, meteors crash and a
  druid's swarm buzzes. Damage over time, debuffs and crowd control now sound when they take hold, not only
  direct hits.

## Known limitations

- The Known limitations of earlier releases still apply, except those a later release lists as fixed:
  see the full notes in [docs/RELEASE_NOTES.md](https://github.com/Kujio/realms-of-emberfall/blob/main/docs/RELEASE_NOTES.md).
- On steep ground part of a large rune circle sinks into the slope.

# Realms of Emberfall 0.15.0

Spells and swings that look the part. The protocol (v24) and the database (schema v13) are the same as 0.14.0, so a 0.14.0 server works with
this client.

## Downloads

- `EmberfallSetup-0.15.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.15.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **Signature spell looks.** Every rank of a spell line shares one look. Fire nukes fly as fireballs and
  cold nukes as a volley of ice shards. Smites and sun strikes come down from the sky as shafts of light.
  Call Lightning strikes as a forked bolt, Hailstorm drops hail and Rain of Cinders drops meteors. Poisons
  land as a green cloud, diseases as rot and a druid's swarm as a buzzing cloud of insects. Prismatic
  spells burst in many colours.
- **Area rings.** An area spell draws a ring on the ground exactly as wide as its reach: around its caster
  for a point-blank spell, and around its first target otherwise.
- **Weapon trails.** A swung weapon leaves a ribbon from its tip through the swing, gold on a critical hit.
- **An icon for every spell and item.** A spell's icon carries a mark for its element, stat or kind of
  control in the corner, and dots for its rank. Weapons are drawn by type (rapier, maul, greataxe, longbow
  and more). An item shows a gem in the colour of its main stat and a mark for its proc. A spell scroll
  shows the spell it teaches.

## What is fixed

- Light columns, novas and beams now fade out smoothly instead of vanishing at the end.
- A ban or mute notice rounds the time left up to the minute ("1 week" rather than "6 days 23 hours" a second
  after a week-long ban). This is the only server change.

## Known limitations

- The Known limitations of earlier releases still apply, except those a later release lists as fixed:
  see the full notes in [docs/RELEASE_NOTES.md](https://github.com/Kujio/realms-of-emberfall/blob/main/docs/RELEASE_NOTES.md).

# Realms of Emberfall 0.14.0

Fairer fights and smoother movement. The protocol changed (v24), so update both the client and the
server. The database is unchanged (schema v13).

## Downloads

- `EmberfallSetup-0.14.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.14.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **Face what you hit while on the move.** Standing still, you turn to your target as before. While
  running, your melee swings, ranged shots and weapon abilities (kicks, bashes, shots) land only on a target
  in front of you; otherwise you are told to face it. Spells and songs never need you to face the target
  (moving still interrupts a spell with a cast time, as before).
- **Recast timers keep counting while you are logged out.** A 15-minute discipline used just before a
  10-minute break is ready 5 minutes after you return. Buffs still pause while you are away.
- **F7 targets the raid's main tank** (the same as `/tmt`); it can be rebound in the key settings.

## What is fixed

- **Fewer snap-backs on a poor connection:** each movement update now carries the few before it, so the
  server makes up a lost one instead of pulling you back.

## Known limitations

- The Known limitations of earlier releases still apply, except those a later release lists as fixed:
  see the full notes in [docs/RELEASE_NOTES.md](https://github.com/Kujio/realms-of-emberfall/blob/main/docs/RELEASE_NOTES.md).

# Realms of Emberfall 0.13.0

Raid roles and the last fixes from the codebase audit. The protocol changed (v23), so update both the
client and the server. The database gains columns (schema v13); the server upgrades an older database in
place on its first start.

## Downloads

- `EmberfallSetup-0.13.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.13.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **Main tanks and a puller.** The raid leader names up to three main tanks (`/maintank NAME`, or
  `/maintank 2 NAME` for a slot; Main tank in the raid window) and a puller (`/puller NAME`). Healers
  target the first main tank here with `/tmt` (or `/tmt 2`, or the Tank button). Main tanks can mark
  targets too. The raid window shows everyone's role (MA, MT1-MT3, PL), and the roles last across a
  restart.

## What is fixed

- **Pets no longer dodge a boss's tricks:** its poisons and other on-hit effects land on a pet that tanks
  it, and its rampage can strike the pet or the players beside it.
- **A mob's stun now lands** on the player or pet it hits (it used to deal only its damage).
- **Line of sight** no longer slips past the corner of a dungeon wall.
- **Raid chat** no longer announces a new leader when the leader has not changed, and a group removed from
  the raid is told once.
- **Logging out while dead** with your bind in another zone saves you there once, quietly.
- **Server operators:** the PEM text of the TLS private key is wiped from memory once the login server has
  loaded the key (OpenSSL keeps the loaded key, which TLS needs), and a database upgrade step
  that fails is rolled back and the file is closed (steps that finished before it stay done).

## Known limitations

- Everything listed under Known limitations for 0.12.0 and earlier still applies: see the full notes in
  [docs/RELEASE_NOTES.md](https://github.com/Kujio/realms-of-emberfall/blob/main/docs/RELEASE_NOTES.md).

# Realms of Emberfall 0.12.0

The rest of the codebase audit. Clients and servers of 0.11 and 0.12 work together (protocol v22); the
database is unchanged (schema v12).

## Downloads

- `EmberfallSetup-0.12.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.12.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is fixed

- **Logging in holds up under load.** The login service no longer gives each connection a thread, so a
  crowd of slow or idle connections cannot keep anyone out; a login must come from a live game
  connection, and five wrong passwords for an account from one address make that address wait a minute
  before trying it again (logins to that account from anywhere else are unaffected).
- **Your character list** is never shown short when the server has trouble reading it: it asks again.
- **Quests:** a lore item is never handed over twice (gifts, rewards, quest drops, summoned items), and
  abandoning a quest takes back what its giver gave you.
- **Factions:** standing stops at the top or bottom you can see; nothing builds up out of sight.
- **Fights:** sitting down ends a spell or song; sending your pet in ends feign death and stealth; a
  drain on a charmed monster heals you for nothing; feared monsters stop at their leash; you cannot step
  onto a ferry or accept a resurrection while stunned, mesmerized or feared.
- **Pathing:** monsters headed somewhere far away now find their way instead of standing still.
- **Client:** dungeon walls match the server's exactly (no snaps at corners), the target highlight
  follows a target the server picked (/assist), music no longer jumps in volume, the combat log's slow
  line reads properly, and before the connection is secured the login flow takes only the server's
  greeting (once), its status, a kick or a refused login, and ignores anything else.
- **Server operators:** the health endpoint listens only on the machine itself unless configured.

## Known limitations

- The few audit findings still open are listed in docs/PROGRESS.md (Phase 19).
- Everything listed under Known limitations for 0.11.0 and earlier still applies: see the full notes in
  [docs/RELEASE_NOTES.md](https://github.com/Kujio/realms-of-emberfall/blob/main/docs/RELEASE_NOTES.md).

# Realms of Emberfall 0.11.0

Fixes from a codebase audit. The protocol changed (v22), so update both the client and the server. The
database is unchanged (schema v12).

## Downloads

- `EmberfallSetup-0.11.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.11.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is fixed

- **Druids, wizards and other casters with a full spellbook** can enter the world again (the spellbook
  was too large to send, and the connection closed).
- **Corpses are safe.** A corpse waiting in a zone that loads later no longer vanishes with your gear,
  and a death, a loot or a resurrection is never stored half done, even while the database is having
  trouble.
- **Deleting a character with auction listings** no longer stops the server from saving anything.
- **The login connection** trusts only the server's pinned certificate, and a few idle connections can
  no longer keep everyone from logging in.
- **No way out of a fight:** camping in combat is refused, and logging in elsewhere or being kicked
  leaves a fighter in the world for the usual linger.
- **Fairer fights:** walls block aggro, melee and boss blasts; a boss that resets heals fully; charming a
  monster no longer takes others' kill credit; enrage counts against pets too; song burns tick every 3 s.
- **Items:** a lore item on your own corpse cannot make a second copy; a bag that was filled after it was
  offered stops the trade; a disliked merchant or trainer refuses every request, not just the window.
- **Client:** the mouse is never left captured after a zone change; typing in any text field no longer
  walks your character; no false level-up flourish when you change zones.

## Known limitations

- The audit's remaining medium and low findings are listed in docs/PROGRESS.md (Phase 18).
- Everything listed under Known limitations for 0.10.0 and earlier still applies: see the full notes in
  [docs/RELEASE_NOTES.md](https://github.com/Kujio/realms-of-emberfall/blob/main/docs/RELEASE_NOTES.md).

# Realms of Emberfall 0.10.0

Ranged fighting and raid entry. The protocol changed (v21), so update both the client and the server.
The database is unchanged (schema v12).

## Downloads

- `EmberfallSetup-0.10.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.10.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **Ranged auto-attack.** Press H (or type `/autofire`, or put "Ranged attack" from the abilities
  window on your hotbar) to shoot your target over and over on your bow's delay, while it is in range and
  in sight. Every shot uses an arrow; turning it on turns melee auto-attack off, and back again. Archery
  and throwing skill rise as you shoot.
- **Thrown weapons stack.** Throwing axes come in stacks of up to 20 in the ranged slot, and each throw
  uses one; no arrows needed. Smiths make ten at a time, and monsters drop a handful (arrows too).
- **Raid dungeons stay raid-only.** Anyone inside a raid dungeon without a raid (they logged in there,
  their raid broke up, or a game master sent them in) has 30 seconds to join one before being moved out
  to the dungeon's entrance.
- **Raid marks** clear themselves when the marked monster dies.
- **Working at a station** now shows to everyone around, not just to you.

## Known limitations

- Ranged auto-attack has no minimum range, and arrows fly instantly (no travel time).
- Everything listed for 0.9.0 and earlier below still applies, except that other players now see you
  work at a station (0.9.0's limitation), and that someone not in a raid no longer stays inside a raid
  dungeon: they are moved out after 30 seconds (0.8.0's limitation).

# Realms of Emberfall 0.9.0

Supplies and know-how. The protocol changed (v20), so update both the client and the server. The
database gains a column (schema v12); the server upgrades an older database in place on its first start.

## Downloads

- `EmberfallSetup-0.9.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.9.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **Arrows run out.** Every bow shot uses an arrow from your ammo slot. You are warned at ten left and
  when the last one flies. Fletchers make arrows, and vendors sell them.
- **Recipe books.** The first recipes of every craft are known from the start. Later ones are taught by
  recipe books, one per craft for each band of 50 skill points: read one from your pack to learn its
  recipes. The crafting window shows recipes you have not learned yet dimmed, with the book that
  teaches them. The second volume of each craft is sold by your city's supplier; the rest are quest
  rewards and monster drops.
- **Crafting quests.** A master artisan stands in the middle of each city's crafting yard with quests
  for two crafts: make something, then something harder, and earn the craft's next recipe books.
- **Combines take time.** Each combine takes a couple of seconds, with a progress bar and your
  character at work. Moving, fighting or casting stops it, and nothing is used.
- **Target reticle.** A coloured ring now marks whatever you have targeted: a monster's difficulty
  colour, green for players, gold for NPCs.
- **Name tags** stay a readable size: smaller right in front of the camera, a little larger far away.

## Known limitations

- Other players do not see you working at a station (only your own character moves).
- Everything listed for 0.8.0 and earlier below still applies, except that combines now take time and
  only each craft's first recipes are known from the start (0.6.0's limitation).

# Realms of Emberfall 0.8.0

Raid rules and smarter fights. The protocol changed (v19), so update both the client and the server.
The database gains two columns (schema v11); the server upgrades an older database in place on its
first start.

## Downloads

- `EmberfallSetup-0.8.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.8.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **Raid lockouts.** Sharing the kill of a raid dungeon's boss locks you out of its treasure for 20
  hours (real time, so it runs while you are offline). Locked out, you can still help: you earn the
  experience and quest credit, but the coin and items go to the raiders who were not locked out.
  `/lockouts` lists yours.
- **Raid dungeons are for raids.** The Obsidian Citadel and the Emberwyrm's Lair let in only raids.
- **Main assist.** The raid leader names one (`/raidassist NAME`, or Main assist in the raid window);
  `/assist` with no name, or Assist in the raid window, takes their target.
- **Target marks.** The raid leader or main assist marks up to three monsters (`/mark 1`-`3` on your
  target, `/mark clear`, or Mark target in the raid window). Every raider sees the mark above the
  monster's name.
- **Monsters help each other.** Cultists mend their wounded, mirefolk tidecallers renew theirs, skulk
  warlords drive their war band to strike harder, and High Priest Vaurn mends his servants.
- **Fear makes you run.** A feared character now runs away from whatever frightened them, turning
  aside at walls, instead of standing frozen.
- **Gentler first steps.** Every starting city now has level 1-3 creatures just outside its gate:
  field rats, burrow beetles, spiderlings, hill rooks and wild piglets.

## Known limitations

- Raid-only entry is checked at the dungeon's door: someone who logs in inside, or whose raid
  disbands inside, stays.
- Everything listed for 0.7.0 and earlier below still applies, except that raid dungeons now have
  lockouts and raid-only entry.

## Next

1. More art (dungeon wall pieces, landmark buildings, snakes), and the remaining polish items (arrows
   used up, name tags scaled for distance, recipe books).

# Realms of Emberfall 0.7.0

Raids. The protocol changed (v18), so update both the client and the server. The database gains two
tables (schema v10); the server upgrades an older database in place on its first start.

## Downloads

- `EmberfallSetup-0.7.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.7.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **Raids.** Up to twelve groups (72 players) join together for the Obsidian Citadel and the
  Emberwyrm's Lair. A group leader targets another group's leader and invites their group (the
  invitation pops up; /raidinvite NAME works too). Joining a group in a raid joins the raid.
- **The raid window (Y).** Every group side by side, with each raider's health, level and class; click
  a raider to target them. The raid leader removes groups, hands over the lead, picks the loot rule
  and disbands; a group leader takes their group out.
- **One party.** Everyone in the raid at a kill shares the experience, the coin, quest and faction
  credit, and the monster's attention. The experience bonus counts no more members than a full group,
  so a raid pays out what a group would, split more ways.
- **Master loot.** By default the raid leader holds a raid kill's items and hands each one to a raider
  who was there (Give, in the loot window); everyone hears where it went, including what the leader
  keeps. If the master looter leaves or dies, the job passes to someone still there. The raid can roll need
  before greed instead (/raidloot ng).
- **Raid chat.** /rsay (/rs) and a Raid tab in the chat window.
- **Raids keep.** Like groups, a raid waits for its members across logouts and server restarts. When
  the raid leader goes offline the lead passes to someone online.

## Known limitations

- There are no raid lockouts or raid-only rules for the raid dungeons: a strong group can still try
  them alone.
- Everything listed for 0.6.0 and earlier below still applies.

## Next

1. More art (dungeon wall pieces, landmark buildings, snakes), and the remaining polish items (arrows
   used up, name tags scaled for distance, recipe books).

# Realms of Emberfall 0.6.0

Tradeskills. The protocol changed (v17), so update both the client and the server. The database is
unchanged (schema v9).

## Downloads

- `EmberfallSetup-0.6.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.6.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **Six tradeskills.** Smithing, tailoring, cooking, brewing, fletching and jewelcraft. Each city has
  a crafting yard with a forge, a loom, an oven, a brewing vat, a fletching bench and a jeweler's
  bench, and a supplier who sells the basics and the tools.
- **Make what you need.** Armour of every weight and tier, weapons, shields, jewellery, cloaks, bags,
  bandages, food and drink, potions and arrows: over 650 recipes. Rare pieces need rare drops, and
  each craft's masterwork teaches that skill up to 300.
- **Materials from the world.** Hides and meat from beasts, ore from golems and giants, herbs, gems,
  silk and heartwood, each tier from monsters of its level band.
- **Skill through practice.** Each combine may teach you something until the recipe is trivial for
  you. A failure can cost materials, but never your tools. Talk to a station (T) to open it; your
  tradeskills are also in the skills window (J).

## Known limitations

- A combine is instant, and every recipe is known from the start.
- Everything listed for 0.5.0 and earlier below still applies.

## Next

1. Raid tools (0.7.0), and more art (dungeon wall pieces, landmark buildings, snakes).

# Realms of Emberfall 0.5.0

Towns, groups and the map. The protocol changed (v16) and the database gains two tables (schema v9,
upgraded in place at the first start), so update both the client and the server.

## Downloads

- `EmberfallSetup-0.5.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.5.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **Your group waits for you.** Log out, lose your connection, or sit through a server restart, and
  you keep your place in the group for 15 minutes. You're back in it the moment you return. Offline
  members show greyed in the group window, and the lead passes to someone who is online.
- **Guards defend their towns.** Lead a monster to a city's gate and the gate wardens (two of the
  city's guards, posted just outside) attack it and call for help. If they do most of the work, they claim the kill: no experience or loot for anyone.
- **A world map.** The map's World tab now draws the realm: cities and zones joined by their roads,
  coloured by how their levels suit you, with dungeons marked. Click a place to see it and the way
  there. The old list is on the Zones tab.

## Known limitations

- Ferry and teleport routes are listed, not drawn on the map.
- Everything listed for 0.4.0 and earlier below still applies.

## Next

1. More art (dungeon wall pieces, landmark buildings, snakes), tradeskills, raid tools.

# Realms of Emberfall 0.4.0

The world's surfaces: the ground, water, sky and dungeons are textured. Gameplay and the protocol
(v15) are unchanged from 0.3.0, so a 0.3.0 server works with this client.

## Downloads

- `EmberfallSetup-0.4.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.4.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **Textured ground** in every zone: grass, earth, sand, snow, mud and ash by region, with rock on
  steep slopes and on the heights, and no visible repeating pattern.
- **Water:** pools in the Gloomfen Bog and the Saltmarsh Fens, and the Duskmere's sea off Duskmere
  Shore, with a wet band along the water's edge.
- **A real horizon:** the land continues past each zone's edge into hills, or down under the sea.
- **Skies with clouds** and a visible sun, overcast in the bog and the ash lands, clear over the
  badlands.
- **Dungeons:** brick, flagstone, rough cave rock, carved blocks and tiles, by dungeon.

## Measured

- About 1 ms more per frame outdoors on integrated graphics (Intel Iris Xe: 124 to 143 FPS in an
  empty view, from 146 to 161). Cities and dungeons are unchanged.
- The client download is 3 MB larger (183 MB).

## Known limitations

- The water is for looking at: nobody swims, and it does not slow anyone.
- Clouds do not move.
- Everything listed for 0.3.0 and 0.2.0 below still applies.

# Realms of Emberfall 0.3.0

Security: everything the game sends after you log in is now encrypted. Gameplay and art are unchanged
from 0.2.0, but the protocol changed (v15), so update both the client and the server.

## Downloads

- `EmberfallSetup-0.3.0.exe`: Windows installer (per-user, no administrator prompt).
- `EmberfallClient.exe`: the same client as one portable file.
- `emberfall-server-0.3.0-docker.tar.gz`: the server image (`docker load < file`), also on GHCR.
- `SHA256SUMS.txt`: checksums.

The Windows builds are not code-signed: SmartScreen asks once (More info → Run anyway).

## What is new

- **Encrypted game traffic:** chat, tells, movement, trades and everything else after login is
  encrypted and authenticated. The key comes over the same TLS login that protects your password,
  so it only ever reaches the server you trusted. A forged or replayed packet is refused, and a
  tampered connection is closed.
- **Old clients** get a clear "please update your client" message.

## Measured

- The server's tick time with 150 players is unchanged (3.4 ms average, 5.1 ms p99 of a 50 ms budget).
- Each packet is 24 bytes larger.

## Known limitations

- The connection's opening exchange is not encrypted: the version check, the server certificate,
  the message of the day, and the one-use login ticket the client hands over just before
  encryption starts. The ticket is no password: it works once, for 30 seconds, and only on the
  connection it was issued for, and whoever presents it gets a connection sealed with a key only
  the real client has.
- Everything listed for 0.2.0 below still applies, except encryption.

# Realms of Emberfall 0.2.0

The art pass: the whole game now has one low-poly, flat-shaded look, real music and sound, and a
graphics quality setting. Gameplay is unchanged from 0.1.0 (protocol v14: update both client and server).

## What is new

- **Characters:** Polyfork models for every race and gender (CC BY 4.0) with retargeted CC0
  animations; your chest armour picks the outfit and its level tints it, and helmets show. Other
  players see your gear change.
- **Mobs, pets and NPCs:** 43 monster and townsfolk models and 19 animals in the same style.
- **Spell effects:** casts, projectiles, impacts, heals, buffs, ground rings and crowd-control markers
  coloured by school; screen cues for low health, crowd control and level ups.
- **Environments:** trees, rocks, buildings and ruins per biome and per city, ground clutter, dungeon
  decoration, and each biome's own light, fog and sky.
- **Interface:** one theme over every window, icons for spells and items, scaling from 720p to 4K.
- **Audio:** music and ambience per zone, boss and battle themes, footsteps per surface; Master, Music,
  Ambient, Effects and Interface volumes.
- **Graphics quality:** Low, Medium and High (shadows, anti-aliasing, draw distances, clutter, effects).
- **Credits** on the login screen and in the game menu, with every asset's author and licence.

## Measured

- **FPS** in a hub with 100 simulated players (about 230 characters in view, 1920x1080, Intel Iris Xe
  integrated graphics): Low 47, Medium 33, High 30 on average.
- **Download size:** about 180 MB.

## Known limitations

- Some race and gender combinations borrow another's model; snakes, a few monsters and dungeon walls
  are still placeholders (docs/ART_TODO.md).
- Game traffic after login is not encrypted (passwords are: they only travel over TLS).
- Tradeskills, a guild bank and raids beyond the two raid-tier dungeons are not in yet.

# Realms of Emberfall 0.1.0

The first release: a complete level 1-60 game loop on an authoritative server, with placeholder art.

### What is in it

- **14 classes** with 25-30+ original abilities each (spells from scrolls into up to 8 gems, songs,
  disciplines, pets, positionals, stealth, feign death, charm, illusions), **8 races**, 3 starting cities.
- **Combat:** tab-target auto-attack, hotbar abilities, cooldowns and a global cooldown, threat and
  taunts, crowd control (mez, root, snare, stun, slow, fear, charm) with resists, buffs and debuffs with
  stacking rules, DoTs and HoTs, cast interrupts, sit/rest regeneration.
- **Progression:** levels 1-60 with con colours, group experience for up to six (with a bonus per
  member and tougher mobs worth more), death with an experience penalty and a corpse run, resurrection.
- **World:** 3 hubs, 13 outdoor zones and 10 procedural dungeons (2 raid-tier) across four level bands,
  connected by zone lines, ferries, teleport stones and Druid and Wizard portals; 160+ mob types with
  factions and special abilities; dungeon bosses with mechanics.
- **Items:** 700+ items across every slot, weapon kind and armor weight, procs and click effects, loot
  tables with rare drops, need/greed and round-robin group loot, vendors, a bank, secure trade and an
  auction board.
- **Quests:** 81 quests (kill, collect, deliver chains) including an epic chain per class.
- **Social:** say, shout, tells, group, guild, OOC and emotes; groups, guilds with ranks, friends and
  ignore lists, `/who`; game master tools with an audit log, bans and mutes.
- **Client:** settings (window mode, resolution, vsync, volumes, rebindable keys), a loading screen,
  clear disconnect messages, the server's message of the day and population on the login screen,
  placeholder sound effects.
- **Server operations:** Docker and systemd deployments, online backups with integrity checks, refusal
  to start on a damaged database, a health endpoint with tick percentiles, CPU and bandwidth, graceful
  shutdown that saves everyone, a 30 s linger for characters dropped mid-fight.

### Measured

- **Balance:** every class reaches 60 within 0.76-1.15x of the median solo time and 0.94-1.08x grouped
  (simulated; details in docs/DECISIONS.md). Grouping is the faster way to level.
- **Load:** 300 simulated players in four zones: tick mean 6.5 ms, p99 9.5 ms (budget 50 ms),
  ~100 MB of memory, ~15 KB/s sent per player.

### Known limitations

- Placeholder art and sound everywhere (the art pass is next).
- Game traffic after login is not encrypted (passwords are: they only travel over TLS).
- Groups are not saved across a server restart; tradeskills, a guild bank and raids beyond the two
  raid-tier dungeons are not in yet.
- Warriors and Monks level fastest solo; priests slowest (see docs/DECISIONS.md).

