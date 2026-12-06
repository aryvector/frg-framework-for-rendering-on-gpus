# Review log

`Review.bat` reports things a reviewer would raise. Some of them you will
disagree with, and that disagreement is worth more than silently complying.

Record each one you rejected, and why. Over six parts this becomes your own
style guide — one you derived rather than adopted.

## Format

```markdown
## performance-unnecessary-value-param — rejected
**Where:** Allocator::Allocate, the AllocationDesc parameter
**What it said:** copied per call, only read, consider a const reference
**Why I disagreed:** the struct is three words and taking it by value lets the
compiler keep it in registers. Measured: no difference either way, so I kept
the form that reads better at the call site.
**Would I revisit:** if the struct grows past four members, yes.
```

The "would I revisit" line is the one that makes this useful later. A decision
without its conditions is just a preference.

## Entries

<!-- Add yours below. Keep the rejected ones; the accepted ones need no record. -->
