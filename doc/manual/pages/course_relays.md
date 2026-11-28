---
title: Relays
keywords: Courses, Relay, One-man relay, Legs, Variations, Variants, Branches, Teams
parent: Course Setting
last_modified_date: 28 November 2026
nav_order: 0.4
---

A relay is a course with legs and with *variations*: places where runners go to different controls,
so that they cannot follow each other. The course lists the controls of all runners once;
what one runner runs is a *variant* of the relay.
FOOM derives the variants from the variations and allocates them to the teams.

A relay is set in the [course dock](course_dock.md) (**Courses > Course setting**) like any other course:
with **Type:** and **Legs:** it becomes a relay, and **Insert other...** puts the variations into it.


### Type and legs

**Type:** is *Normal course*, *Relay* or *One-man relay*.
In a relay the legs are run by the runners of a team, one after another.
In a one-man relay one runner runs all of them as loops.

**Legs:** is the number of legs of a relay, or of loops of a one-man relay, from 2 to 26.
A course which is made a relay starts with three legs, a one-man relay with two.

A relay or a one-man relay can have one class only (see the classes of the course dock).
**Runners** of that class is the number of teams, and **First number** the start number of the first team.

A change of the type or of the legs is refused with a message when the variations of the course do not
fit it: a course with variations cannot be made a normal course, and the number of legs must suit the
branches which are there.


### Variations

There are two kinds of variation.

- At a *team variation* the runners of different teams go to different controls.
  It has two or more branches, named *A*, *B*, *C* and so on. Every team runs every branch, on
  different legs, so that at the end all teams have run the same controls.
  The number of branches is the number of legs which are run at this place, or divides it:
  with four legs a team variation has four branches or two.
- At a *leg variation* the runners of different legs go to different controls.
  Each branch says which legs run it, and every leg which is run at the place is in exactly one branch.
  A leg variation with the branches *1-2* and *3* sends the first two legs one way and the third leg
  another way.

A variation can stand inside a branch of another variation. Inside a branch of a leg variation only the
legs of that branch are run, and a team variation there counts these legs.
Between two variations which follow each other there must be a control.


### Entering a variation

1. Choose the relay in **Course:** and make the item current behind which the variation is to begin,
   usually the control at which the runners part.
2. Open **Insert other...** and choose *Team variation...* or *Leg variation...*.
   Both are available only for a relay or a one-man relay, and need two legs at least at this place.
   - *Team variation...* asks for the number of branches and proposes the number of legs at this place.
   - *Leg variation...* asks for the legs of each branch, with dashes between the legs and commas between
     the branches. It proposes all legs but the last against the last, such as `1-2, 3`.
3. The variation appears in the list of items with its markers: *Team variation, 3 branches*,
   *Branch A*, *Branch B*, *Branch C* and *End of team variation*, or *Leg variation*,
   *Branch for legs 1-2*, *Branch for legs 3* and *End of leg variation*.
   The items of a branch are indented under its marker.
4. The marker of the first branch is current. Select the controls of this branch in the list of course
   objects and click **Insert**. Then make the marker of the next branch current and insert its controls.
5. Make the end marker current to go on with the controls which all runners visit again.

The markers of a variation cannot be removed or moved one by one.
**Remove variation** takes the variation of the current marker out of the course with all that is in it,
after a question which says how many items leave the course. The course objects stay in the map.

A change which would leave the relay with a fault is refused, and the message names the fault,
for example *There must be a control between two variations.* or
*A variation needs at least two branches.*
In a relay which has a fault already, such as one from a file, items can be inserted, removed and moved
without this rule, so that the relay can be mended.
The consistency check lists the faults of all relays;
see [Course statistics, check and report](course_reports.md).

The tool **Compose course** does not work on a course with variations.


### The diagram

**Diagram** shows a course with variations as a diagram in place of the list of items: the items from top
to bottom, the branches of a variation side by side and joined again at its end.
A click on a cell makes its item current, so that **Insert**, **Remove**, **Insert other...** and
**Remove variation** act there.
Clear **Diagram** to see the list again. The switch is available only for a course with variations.


### Variants

A variant is the course of one runner: a leg, and one branch of every team variation which is run on
that leg. Its code is the number of the leg and the letters of its branches, such as *1AB* or *3B*.

A relay has a list of its variants beside **Course:**. The variant which is chosen there is the one which
the dock measures in **Length:** and which is drawn over the map with its lines, its numbers and its
control descriptions. The route analysis and the preview of a course map use it as well.
A relay whose variations have a fault has no variants; it shows a dash as its length and is not drawn.


### Allocation to teams and legs

FOOM allocates the variants to the teams by itself. The number of teams and their start numbers come
from the class of the relay: **Runners**, or the numbers from **First number** to **Last number** when
**Runners** is empty.

- Every team runs each branch of every team variation equally often: once when the variation has as many
  branches as legs, twice when it has half as many.
- The possible orders of the branches are used equally often among the teams.
- Among the orders which are used least, a team gets the one which differs most from those of the two
  teams before it.

The allocation depends on the relay and on the number of teams only: the same relay gives the same
allocation every time, and with more teams the first teams keep their variants.
When a relay has more than 20,000 possible combinations of orders, the branches rotate from team to team
instead.

In a one-man relay every runner counts as a team, and the allocation gives the runner the branches of
each loop.

The allocation is written as a text file by **Courses > Export relay variations...**
(see [Importing and exporting courses](course_interchange.md)),
and the maps of the runners are printed by it (see [Course maps](course_maps.md)).
