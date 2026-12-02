# Bundled reference catalog

`native/assets/routes.json` retains the six routes and representative durations
specified by PRD v4. Normal session duration is not editable; demo duration is
60 seconds. Every session stores its route snapshot.

## Airport check

On 2026-12-02, IATA codes and rounded coordinates were compared with the
[OurAirports public-domain dataset](https://ourairports.com/data/), downloaded
from its [published CSV](https://davidmegginson.github.io/ourairports-data/airports.csv).
CGK, SUB, DPS, SIN, KIX, NGO, and FUK match their intended airports. Nagoya refers
to the city served by Chubu Centrair in Tokoname; Denpasar refers to the city served
by I Gusti Ngurah Rai in Kuta/Badung.

## Duration provenance

Durations are inherited PRD reference values: 95, 75, 105, 380, 400, and 360 minutes.
The `verified_at: 2026-12-01` metadata is inherited from the earlier catalog.
It is not a claim that this implementation freshly established the airline values.

The old Garuda source redirected to a generic destination page on 2026-12-02.
The supplied Singapore Airlines URLs returned destination content without the
quoted duration ranges. These URLs are retained as inherited provenance; a
fresh independent published-duration verification is still outstanding.

The app labels these as **Durasi penerbangan referensi**. They are not live
schedules, travel guarantees, or externally fetched runtime information.
