---
title: Dataview Dashboard
created: 2026-05-24
type: dashboard
---

# OmniForge Dashboard

```dataview
TABLE created, type
FROM "wiki"
WHERE type != "log"
SORT created DESC
```

## Recent Log Entries

```dataview
TABLE Timestamp, Operation, Domain, Summary
FROM "wiki/log"
LIMIT 20
SORT Timestamp DESC
```
