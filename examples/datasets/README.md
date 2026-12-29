# Array maths on real data

Each program uses numbers from a published dataset. Run one with:

```
swa run examples/datasets/planets.swa
```

| Program | What it does | Array maths |
|---|---|---|
| `planets.swa` | Your weight on each planet, and how long sunlight takes to get there | `gravity / 9.8 * my_weight` |
| `dakar_climate.swa` | Which months in Dakar are warm, cool or rainy | `rain_per_day * days` |
| `population.swa` | How eight African countries grew in ten years | `people_2023 - people_2013` |
| `iris.swa` | Tells three kinds of iris apart by the size of their petals | `petal_length * petal_width` |
| `negative.swa` | Turns a picture into its negative | `-picture + 16` |
| `digits.swa` | Reads handwritten digits by finding the closest known picture | `mystery[m] - known[digit]` |

## Where the numbers come from

- **Planets:** NASA, [Planetary Fact Sheet](https://nssdc.gsfc.nasa.gov/planetary/factsheet/).
- **Dakar climate:** NASA POWER, [monthly averages for 2001-2025](https://power.larc.nasa.gov/) at 14.69 N, 17.44 W. They come from a weather model of the area, not from a single weather station.
- **Population and land area:** World Bank, [SP.POP.TOTL](https://data.worldbank.org/indicator/SP.POP.TOTL) (2013 and 2023) and [AG.LND.TOTL.K2](https://data.worldbank.org/indicator/AG.LND.TOTL.K2) (2021), CC BY 4.0. Land area is cut to whole km2.
- **Iris:** R. A. Fisher, [Iris](https://archive.ics.uci.edu/dataset/53/iris), UCI Machine Learning Repository, CC BY 4.0. All 150 flowers.
- **Digits:** E. Alpaydin and C. Kaynak, [Optical Recognition of Handwritten Digits](https://archive.ics.uci.edu/dataset/80/optical+recognition+of+handwritten+digits), UCI Machine Learning Repository, CC BY 4.0. The first 20 pictures of the test file: 10 known and 10 to guess. Each picture has 8 x 8 dots, from 0 (white) to 16 (black).
