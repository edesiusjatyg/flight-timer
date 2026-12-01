# Asset and data sources

- `public/earth.jpg`: NASA Earth (A) texture from the official NASA 3D Resources repository: https://github.com/nasa/NASA-3D-Resources/tree/master/Images%20and%20Textures/Earth%20(A) . NASA imagery is generally not subject to copyright in the United States; NASA endorsement is not implied. Media guidelines: https://www.nasa.gov/nasa-brand-center/images-and-media/ .
- Airplane: original procedural Three.js geometry in `components/Globe.tsx`; no external model dependency.
- Airport coordinates: OurAirports public-domain airport dataset, https://ourairports.com/data/ . Seven coordinates are embedded in `lib/catalog.ts`; coordinates are rounded from the dataset. IANA time zones are curated for the cities. Validate markers visually against the texture before a presentation.
- Route durations: published airline reference values documented in PRD section 6. Catalog records retain source URL, verification date (2026-12-01, inherited from PRD), and duration basis. These are representative references, not operational schedules or live travel information.
- Lucide icons: ISC license, https://lucide.dev/license .
- DM Sans and Manrope: Google Fonts, SIL Open Font License. CSS requests these optionally; system sans-serif works offline.
