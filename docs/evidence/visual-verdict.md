# Flight Timer PRD v4 — bounded visual verdict

## Disposition

Ship the listed fixes. This verdict approves these four visual findings only.

## Evidence checked

- `paused-1024x640.png`, `flight-1024x640.png`, `landing-1024x640.png`, `save-failure-empty.png`, and `save-failure-activity.png`
- `route-picker-1280x720.png`
- `flight-activity-1024x640.png`, `boarding-activity-1024x640.png`, `landing-activity-1024x640.png`, and `history-activity-1024x640.png`

## Scores per finding

1. **Pinned actions at 1024×640 — Resolved.** Running pause/end, paused resume/end, and landed next-flight actions fit in the viewport. The failed-save capture shows the next-flight action disabled and visible.
2. **Route selector labels — Resolved.** Origin and destination dropdowns show airport names and codes; the preview also shows city/country names and route details.
3. **120-character activity — Resolved.** Long activity text remains legible across soft wraps in flight, boarding, landing, and history views, with inner scrollbars visible where needed.
4. **Save failure wording — Resolved.** The failure state says “BELUM TERSIMPAN” and “COBA SIMPAN LAGI,” shows the write failure, and does not show a saved claim in the failed-save capture.

## Required remaining work

None for these four findings.

## Scope and limitations

This is a screenshot-based review of the listed findings, not approval of the full PRD. No Windows manual-testing claims are made. The four Credits placeholders were explicitly user-approved and were not reviewed as findings.
