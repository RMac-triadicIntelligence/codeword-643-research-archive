# The December 3 learner inside the coding workbench

Rusty Williams McMurray’s *Six Organisms, One Room* learner keeps its own history across encounters. It chooses between two available actions. For each action it retrieves up to five observations nearest to the present state by squared Euclidean distance, computes a Laplace-smoothed fraction of successful outcomes, and chooses the higher score. It explores using a pre-drawn random choice, with a rate that declines over time. A round closes after all six have acted. Each communication arm decides who receives the original state, action and eventual binary outcome. The shuffled control rotates decision states among the other five senders while keeping each action with its true outcome. Repeated observations at a cutoff contribute the corresponding fraction of their average result.

`controller.py` ports the learner and the three communication conditions to standard-library Python. The current caller supplies code-search observations, the two available moves, and a check of the chosen move’s success. The historical experiment supplied observations from an eight-variable simulated body and measured recovery after an immediate or delayed external push. The port transfers the experience rule. The coding workbench supplies a new problem and score.

## Reproduce the lineage check

From the package root run `python3 lineage/check_controller.py`. It compares the port’s decisions with evidence preserved in the December 3 archive. The check replays all 128 encounters for each member and 16 fixed, stratified test positions at each of the nine evaluation checkpoints. It uses the first and last historical room seeds, 41000 and 41023, in all three original communication conditions. The expected actions come directly from the stored receipts. The bootstrap example uses the historical training-catalogue order for equidistant cases. In an open-ended search, equidistant distinct observations default to a deterministic lexical order of state coordinates.

The replay produced:

```
4608 historical training actions and 5184 held-out decisions matched exactly.
Six members, two historical room seeds, all three communication arms.
```

To reconstruct the fixture from the original archive, run `python3 lineage/build_fixture.py /path/to/McMurray_Memory_to_Contemplation_Research_Archive_2026-12-03_v1.zip`. Only this fixture-building step uses NumPy. The builder checks the source archive SHA-256 `2dfc3f467312841c9ef9f883660c4766d53d1a9627ec0d4e3cb67603598aa855` and all three extracted members. The frozen source is `Memory_to_Contemplation/work/six_room/room.py`, SHA-256 `aeaf0dbdff56627d1c4213efeec6c8494e0bfa9c467db0db7806f12a238bb1d7`. The preserved original decisions live in `room_receipts.npz`; the corresponding simulated states live in `physics.json`.

[Original research archive](https://chatgpt.com/library?file_id=libfile_fde3_f-67f92f97730c8191ae6b159bdc83917c_ed3bfbf840cc8191949962c41ea8a863&account_id=personal)
