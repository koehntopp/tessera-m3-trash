# M3 Trash

The next bin collection and a timeline of the coming days, on a Tessera screen, in the Material 3 look of
[j0sp0r/m3-cards](https://github.com/j0sp0r/m3-cards): a slim take on its waste card, with the hero and the timeline.

- **Hero**: the bins of the next pickup on the first line, and when they come on the second — the days ("in 6 days",
  and today and tomorrow are words), the weekday or the date, as the **Second line** option says. Several bins on the
  same day are named together. The icon is a bin in the colour of the next pickup; the option **Bins on a shared day**
  shows one per bin that day, side by side. A **Label** of your own sits above when you set one.
- **Timeline**: the hero's bottom line, one marker per bin over the coming days (7–28), with today, the middle and
  the end marked below. Bins on the same day stack, and a group at the end stays inside the track. Collections
  beyond the span are left out instead of piling up at the end. A tile without room for it shows the hero alone.
- **Colours**: the screen's own — paper blue, bio green, recycling and the yellow bag amber, glass purple, bulky
  waste slate, the rest grey, read from the bin's name in German, English, French and Dutch, the way the M3 card
  does it. A bin can be renamed in Home Assistant to steer it; Tessera tiles take no colour of their own.
- **Tap the tile** for the coming collections: a row per bin, soonest first, each with its colour and its day.
- English, German and Dutch.

## Set up

1. Add the plugin to a screen in Tessera. The screen builds once.
2. In Layout, place the **Trash** tile from the library's Plugins group.
3. In the inspector, give it your bins: a sensor each, up to six. A bin's sensor is one of
   [Waste Collection Schedule](https://github.com/mampfes/ha-waste_collection_schedule)'s, as it comes, or with its
   state the days to the collection (`value_template: '{{ value.daysTo }}'`) or the date itself (`{{ value.date }}`);
   any other sensor in one of those shapes works the same. A bin that sends its message the way the WCS sensors do by
   default ("Bio in 6 days") is read, too.
4. Choose what the hero leads with — weekday, days or date — and whether the timeline shows.

## Good to know

- A sensor that is unavailable drops out until it has a value again; with no bin to show, the tile says so.
- A Waste Collection Schedule sensor's name reads without its device's: "Waste Collection Schedule Altpapier" shows
  as "Altpapier".
- The tile counts on the screen's own clock and changes at midnight.
- The timeline's span is the tile's **Timeline days**, 7 to 28.
- A card shows the bins of the tile you tapped, in the order they come.
