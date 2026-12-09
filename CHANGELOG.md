# Changelog

## 0.1.6
- A Waste Collection Schedule sensor's name reads on the tile and the card without the device's prefix:
  "Waste Collection Schedule Altpapier" shows as "Altpapier", short enough for the smallest tile.

## 0.1.5
- The tile leads with the bins: their names on the first line, when they come on the second ("In 6 days", the weekday
  or the date, as the **Second line** option says). "Next collection" is gone; a label of your own sits above when you
  set one, and the option now picks the second line.

## 0.1.4
- A tile that shows one well per bin no longer lets the second well and its icon stand on the words: the wells sit
  side by side and the text starts behind them, or under them when the tile is too small for both.
- The bin's icon reads on its well in the light look too: its ink is deepened there, as on the dark look it already was.

## 0.1.3
- The timeline sits under the hero on every tile, not beside it on wide ones: icons left, the words above, the
  track below.

## 0.1.2
- The colour of a bin reads the German "grün" now, too: a bin called "Grüne Tonne" was muted grey, not green.

## 0.1.1
- A bin sensor may now send the message Waste Collection Schedule's bin sensors use by default ("Bio in 6 days",
  "Plastikmüll in 10 tagen"): the days after the last " in " are read, so such a bin works with no value template.

## 0.1.0
- A bin whose sensor counts days now waits for the screen's clock like a dated one, instead of showing a weekday
  counted from 1970 while the clock is not set.
- A language without a words-for-days form reads as the collection's weekday instead of "today".
- First version: the next bin collection and a timeline of the coming days, from up to six bin sensors, with a card
  that lists them in the order they come.
