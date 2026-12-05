"""Six-member contextual memory ported from McMurray's December 3 room.py.

Python standard library only. The caller supplies the problem, the exploration
and tie draws, and the independently verified outcome of the chosen action.
"""
from math import sqrt


def epsilon(round_number):
    """Historical exploration schedule, with the first encounter numbered 1."""
    if round_number < 1:
        raise ValueError('round_number starts at 1')
    return max(0.08, 0.40 / sqrt(1 + round_number / 8))


class Member:
    """One initially empty, persistent contextual learner for two actions.

    `state_order` optionally sets the tie order between distinct equally near
    states, matching the historical training-case order. Dynamic cases default
    to lexical coordinate order, which is independent of message arrival.
    """

    def __init__(self, state_order=None):
        self._records = {}
        self._dimension = None
        self._order = None if state_order is None else {
            tuple(state): i for i, state in enumerate(state_order)
        }

    def _state(self, state):
        state = tuple(state)
        if not state or (self._dimension is not None and len(state) != self._dimension):
            raise ValueError('observations must have the same positive dimension')
        return state

    def remember(self, state, action, outcome):
        if action not in (0, 1) or outcome not in (0, 1):
            raise ValueError('both the action and its outcome must be binary')
        state = self._state(state)
        if self._order is not None and state not in self._order:
            raise ValueError('recorded state is missing from the supplied training catalogue')
        self._dimension = len(state)
        counts, wins = self._records.setdefault(state, ([0, 0], [0, 0]))
        counts[action] += 1
        wins[action] += outcome

    def choose(self, state, tie):
        if tie not in (0, 1):
            raise ValueError('tie must be 0 or 1')
        state = self._state(state)
        def proximity(other):
            squared_distance = sum((a - b) ** 2 for a, b in zip(state, other))
            stable_key = other if self._order is None else self._order[other]
            return squared_distance, stable_key

        nearest = sorted(self._records, key=proximity)
        used = [0, 0]
        wins = [0.0, 0.0]
        for other in nearest:
            recorded, won = self._records[other]
            for action in (0, 1):
                n = min(recorded[action], 5 - used[action])
                if n:
                    # A repeated case at the fifth-neighbor cutoff contributes
                    # its mean win rate, just as in the original vectorized rule.
                    wins[action] += n * (won[action] / recorded[action])
                    used[action] += n
            if used == [5, 5]:
                break
        p0, p1 = ((1 + wins[a]) / (2 + used[a]) for a in (0, 1))
        return int(tie if p0 == p1 else p1 > p0)


def distribute(members, records, arm):
    """Commit one completed simultaneous six-member round of direct episodes."""
    if len(members) != 6 or len(records) != 6:
        raise ValueError('a complete round must contain six members and six direct episodes')
    if arm not in ('private', 'shared', 'shuffled'):
        raise ValueError('unknown sharing condition')
    for seat, member in enumerate(members):
        member.remember(*records[seat])
        if arm == 'private':
            continue
        peers = [i for i in range(6) if i != seat]
        for j, sender in enumerate(peers):
            source = peers[j - 1] if arm == 'shuffled' else sender
            _, action, outcome = records[sender]
            member.remember(records[source][0], action, outcome)
