# Planetan Program Command Reference

## Argument Types

- `int`

    integer

- `float`

    floating-point (real number)

- `string`

    non-separated text string

- `date`

    formatted date (`yyyy-MM-dd`)

- `time`

    formatted time (`HH:mm:ss` or `HH:mm:ss.fff`)

- `timezone`

    formatted timezone (`+hhmm`)

- `starname`

    flamsteed designation (like `AlpCMa`) or sao number of star

- `changetype`

    level change type:

    * `linear`:     $l(t) = t$
    * `smoother`:   $l(t) = 6 t^5 - 15 t^4 + 10 t^3$
    * `double`:     $l(t) = t^2$
    * `quad`:       $l(t) = t^4$
    * `oct`:        $l(t) = t^8$

## Basic Line Format

<code>_start_ _end_ &lt;event&gt; &lt;args...&gt;</code>

- <code>time _start_</code>

    video time this event starts

- <code>time _end_</code>

    video time this events ends

## Events

### Video Time

<code>_start_ _end_ video</code>

set time video ends

this event **must** exist in any ppc file

### Simulation Time

<code>_start_ _end_ time _date_ _time_ _tz_</code>

- <code>date _date_</code>

- <code>time _time_</code>

- <code>timezone _tz_</code>

change simulation time

### Annual Motion

<code>_start_ _end_ annual _date_ _time_ _tz_</code>

- <code>date _date_ </code>

- <code>time _time_</code>

- <code>timezone _tz_</code>

Change simulation date

### Change Value

<code>_start_ _end_ &lt;value&gt; _level_ _[type=linear]_</code>

- <code>float _level_</code>

    value level this event ends

- <code>changetype _type_</code> (optional)

    change value

values configurable:

- `latitude`

    observation latitude (deg)

- `longitude`

    observation longitude (deg)

- `elevation` 

    camera elevation (deg)

- `azimuth`

    camera azimuth (deg)

    `0` represents south

- `fov`

    camera fov (deg)

- `stars`

    intensity of stars (0-1)

- `planets`

    intensity of planets (0-1)

- `sun`

    opacity of the sun (0-1)

- `moon`

    opacity of the moon (0-1)

- `planetLabels`

    intensity of planet name labels (0-1)

- `timeLabel`

    intensity of time label (0-1)

- `ground`

    opacity of ground (0-1)

- `growRed`, `growGreen`, `growBlue`

    light of grow

- `twilightRed`, `twilightGreen`, `twilightBlue`

    light of twilight

- `skyRed`, `skyGreen`, `skyBlue`

    sky color

- `azGrid`

    opacity of horizontal-coodinate grid (0-1)

- `eqGrid`

    opacity of equatorial-coodinate grid (0-1)

- `ecliptic`

    opacity of ecliptic line (0-1)

### Constellation Lines

<code>_start_ _end_ constLine _name_ _level_ _[type=linear]_</code>

- <code>string _name_</code>

    short name of iau constellation (like `CMa`)

    `all` represents all 88 constellations

- <code>float _level_</code>

    opacity of lines (0-1)

- <code>changetype _type_</code> (optional)

### Figure

#### Add Line

<code>_start_ _end_ add line _tag_ _star1_ _star2_ _[initlevel=0]_</code>

- <code>string _tag_</code>

    tag of this figure

- <code>starname _star1_, _star2_</code>

    start / end stars of this line

- <code>float _initlevel_</code> (optional)

    initial opacity of this figure

#### Add Circle

<code>_start_ _end_ add circle _tag_ _star_ _[radius=10]_ _[initlevel=0]_</code>

- <code>string _tag_</code>

- <code>starname _star_</code>

    center star of this circle

- <code>int _radius_</code> (optional)

    radius in pixel of this circle

- <code>float _initlevel_</code> (optional)

#### Change Figure Progress

<code>_start_ _end_ progress _tag_ _level_ _[type=linear]_</code>

- <code>string _tag_</code>

    tag selected

- <code>float _level_</code>

    progress (0-1)

- <code>changetype _type_</code> (optional)

#### Change Figure Opacity

<code>_start_ _end_ intensity _tag_ _level_ _[type=linear]_</code>

- <code>string _tag_</code>

    tag selected

- <code>float _level_</code>

    intensity (0-1)

- <code>changetype _type_</code> (optional)