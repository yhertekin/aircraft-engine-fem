// Standard handbook ballpark values (Steel ~ AISI 1020, Aluminum ~ 6061-T6,
// Titanium ~ Ti-6Al-4V, Inconel 718) -- fine for a demo, not lab-precision.
export const MATERIALS = [
  { name: "Steel", k: 50, density: 7850, specificHeat: 486 },
  { name: "Aluminum", k: 205, density: 2700, specificHeat: 897 },
  { name: "Titanium", k: 22, density: 4430, specificHeat: 526 },
  { name: "Inconel 718", k: 11, density: 8190, specificHeat: 435 },
];
