# Traceability

Filled in when the manual is built. Every requirement needs a design, and every design
needs a test.

## Requirements without a design

```{needtable}
:filter: type == "req" and not any(x.startswith("DES") for x in links_back)
:columns: id;title
:style: table
```

## Requirements without a single test

```{needtable}
:filter: type == "req" and not any(x.startswith("TST") for x in links_back)
:columns: id;title
:style: table
```

## Designs without a test

```{needtable}
:filter: type == "spec" and len(links_back) == 0
:columns: id;title
:style: table
```

## All designs

```{needtable}
:types: spec
:columns: id;title;links as "Requirements";links_back as "Tests"
:style: table
```
