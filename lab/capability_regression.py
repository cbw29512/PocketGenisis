"""Design-only local capability regression model; no simulation mutations."""
from dataclasses import dataclass
from validate_technology_catalog import validate


@dataclass(frozen=True)
class LocalState:
    # Known = actual living holders in the modeled local scope.
    # Qualified = current demonstrated capability, not historical achievement.
    known: frozenset
    qualified: frozenset


class CapabilityGraph:
    def __init__(self, catalog):
        validate(catalog)
        self.requires = {n["id"]: frozenset(n["requires"]) for n in catalog["nodes"]}
        self.ids = frozenset(self.requires)
        # Topological order is independent of JSON row order.
        remaining = set(self.ids)
        order = []
        while remaining:
            ready = sorted(k for k in remaining if not self.requires[k] & remaining)
            if not ready:
                raise ValueError("cyclic graph")
            order.extend(ready)
            remaining.difference_update(ready)
        self.order = tuple(order)

    def check(self, state):
        if not state.known <= self.ids or not state.qualified <= state.known:
            raise ValueError("unknown technology or qualification without knowledge")
        for key in state.qualified:
            if not self.requires[key] <= state.qualified:
                raise ValueError(f"qualification without active prerequisites: {key}")

    def invalidate(self, state, lost_knowledge=(), failed_capabilities=()):
        """Remove actual lost knowledge and transitively revoke qualifications.

        A blocked dependent may still have living experts; never erase that
        knowledge merely because the upstream production chain broke.
        """
        self.check(state)
        lost = frozenset(lost_knowledge)
        failed = frozenset(failed_capabilities)
        if not lost <= self.ids or not failed <= self.ids:
            raise ValueError("unknown lost or failed capability")
        known = state.known - lost
        active = set()
        for key in self.order:
            if (key in state.qualified and key in known and key not in failed
                    and self.requires[key] <= active):
                active.add(key)
        result = LocalState(known, frozenset(active))
        self.check(result)
        return result, state.qualified - result.qualified

    def learn(self, state, key):
        """Fixture represents actual successful local learning/rediscovery."""
        self.check(state)
        if key not in self.ids:
            raise ValueError("unknown technology")
        return LocalState(state.known | {key}, state.qualified)

    def demonstrate(self, state, key):
        """Fixture represents a new verified physical demonstration.

        Production must supply real worker/material/equipment evidence before
        invoking this transition. This design model cannot verify those facts.
        Relearning a root does not silently requalify its descendants.
        """
        self.check(state)
        if key not in self.ids:
            raise ValueError("unknown technology")
        if key not in state.known or not self.requires[key] <= state.qualified:
            raise ValueError(f"missing knowledge or active prerequisites: {key}")
        result = LocalState(state.known, state.qualified | {key})
        self.check(result)
        return result
