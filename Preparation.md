# Quantitative Trader Interview Preparation Notes

**Target:** Electronic Market Making, Asian equities and equity futures  
**Focus:** Alpha research, automated quoting, inventory and portfolio risk, statistics, Python, and commercial trading judgment.  
**Background bridge:** Leverage experience in C++, exchange connectivity, ETF market making, derivatives, and low-latency systems; demonstrate direct ownership of models, execution quality, risk and P&L.

> These are study notes based on the job description supplied, not an official employer interview syllabus. Formulae are simplified teaching models. Verify exchange-specific tick sizes, contract specifications, fees and rules before production use.

## 1. Four-week study plan

| Week | Core topics | Deliverable |
|---|---|---|
| 1 | Market making, spread, adverse selection, inventory, Avellaneda–Stoikov, queue/fills | Derive a reservation price and explain quote changes |
| 2 | Alpha signals, microprice, order flow, time-series statistics, validation | Build and validate a short-horizon predictor |
| 3 | Equity/futures hedging, factor risk, blocks, P&L attribution, limits | Design inventory and portfolio-risk controls |
| 4 | Python research, event-driven backtesting, simulator, mock interviews | Present an end-to-end trading strategy and results |

## 2. Market-making economics

A market maker posts bid and ask prices, earns spread when buying and selling at favorable prices, but faces inventory exposure, adverse selection, fees, and hedging costs.

**P&L decomposition (conceptual):**

`Net P&L = spread capture + mark-to-market / alpha P&L - adverse-selection loss - fees - hedging costs - financing/borrow costs`

Avoid double counting: define spread capture and markout P&L against consistent reference prices and horizons.

### Spread choice

- Wider quotes: potentially higher profit per fill, lower fill rate.
- Tighter quotes: potentially more fills, but greater adverse-selection exposure.
- Optimal width depends on expected fair-value movements, fill intensity, competition, volatility, tick size, fees, and risk.
- Quote **center** and **width** are distinct decisions; asymmetric bids/asks may be preferable to symmetric quotes.

### Adverse selection

A fill is adversely selected when subsequent fair value moves against the executed side: a buy fill followed by a price decline, or a sell fill followed by a price rise.

For fill side `s = +1` (buy) or `-1` (sell), execution price `p`, and future reference mid `m(t+h)`, signed markout is:

`markout(h) = s * (m(t+h) - p)`

Positive is favorable for the market maker, before costs. Compare across horizons, regimes, quote locations and inventory buckets. Separate spread earned at execution from subsequent mid movement when analyzing components.

### Queue position and fills

At a price level, execution depends on queue priority, volume ahead, cancellations, incoming aggressive flow and venue rules. A naive fill model that assumes any touched quote is filled is optimistic. Consider cancel/replace latency, partial fills and stale quotes.

## 3. Fair value, microprice and short-horizon alpha

**Mid:** `m = (best_bid + best_ask) / 2`.

**One-level microprice:**

`microprice = (ask_price * bid_size + bid_price * ask_size) / (bid_size + ask_size)`

Example: bid 100.00 / 20,000 shares, ask 100.02 / 5,000 shares: mid = 100.01, microprice = 100.016. The difference is a *candidate* pressure signal, not guaranteed alpha.

**Order-book imbalance:** `I = (bid_size - ask_size) / (bid_size + ask_size)`, bounded between -1 and 1 for nonnegative displayed sizes and positive total depth.

**Order-flow imbalance (OFI):** captures changes in displayed demand/supply through quote updates and trades; precise construction depends on data granularity. It is not the same as a static depth imbalance.

Other candidates: signed trade flow, short-term momentum/reversal, correlated stocks, ETF/basket deviations, futures lead-lag, intraday seasonality, volatility regime, and queue dynamics.

**Fair value model:** `FV_t = mid_t + alpha_t`, where alpha is an estimated *price change* over a specified forecast horizon. Define whether alpha is in currency, ticks, bps, or return units.

### Research workflow

1. Define prediction target and executable decision horizon.
2. Reconstruct event-time features using only information available at decision time.
3. Split train/validation/test chronologically; guard against overlapping-label leakage.
4. Estimate predictive quality: conditional returns, calibration, information coefficient, hit rate and uncertainty.
5. Measure decay at multiple horizons and by market regime.
6. Translate forecasts into expected *net* execution P&L with queue, fees, market impact and inventory.
7. Stress-test stability across instruments, sessions and out-of-sample periods.
8. Monitor live drift and stop or reduce risk when assumptions break.

**Important:** statistical significance alone does not imply tradable profitability.

## 4. Inventory-aware optimal quoting

### Simplified inventory adjustment

`reservation_price = fair_value - lambda * inventory`

For a positive long position, the reservation price shifts downward when `lambda > 0`, encouraging sales and discouraging further buys. The coefficient must have compatible units and may depend on volatility, liquidity, holding horizon and risk limits.

**Symmetric baseline:** `bid = reservation_price - half_spread`, `ask = reservation_price + half_spread`.

In practice optimize each side separately using expected fill probability, conditional post-fill price move, fees, inventory and queue position.

### Avellaneda–Stoikov intuition

Under a stylized Brownian-price and exponential-utility model, a commonly quoted approximation is:

`r = S - q * gamma * sigma^2 * (T - t)`

`S`: reference price; `q`: signed inventory; `gamma`: risk aversion; `sigma`: volatility in model-consistent units; `T-t`: remaining horizon.

Under a particular exponential fill-intensity assumption, a common approximate full optimal spread is:

`delta_bid + delta_ask = gamma * sigma^2 * (T-t) + (2/gamma) * ln(1 + gamma/k)`

where `k` governs the decay of fill intensity with quote distance. These expressions rely on strong assumptions; real books have ticks, discrete queues, clustered fills, jumps and constraints.

**Derivation practice:** explain utility maximization, price risk of inventory, the role of fill intensities, and why increasing inventory shifts both quotes downward.

### Worked quoting case

Book: 100.00 bid (20,000), 100.02 ask (5,000). Inventory +30,000 shares. Predicted 5-second alpha +0.015.

- Mid = 100.01.
- Alpha-adjusted fair value = **100.025** (if the model predicts a 0.015 absolute increase from the mid).
- Microprice = **100.016**; it is a separate signal, so do **not** automatically add both microprice premium and alpha if the alpha model already uses imbalance.
- Reservation price = `100.025 - lambda * 30,000`.
- **Exact bid/ask cannot be determined** without `lambda`, spread/fill models, tick size, fees and limits.
- Long inventory argues for skewing toward sales; positive alpha argues against indiscriminate liquidation. Optimize the trade-off.

## 5. Hedging stocks with equity futures

For a portfolio of market value `V`, beta `beta` to the chosen index, futures price `F` and contract multiplier `M`:

`number_of_futures = beta * V / (F * M)`

A long beta exposure generally calls for **short** futures to neutralize broad index sensitivity. Round to allowed contracts and confirm currencies and contract specifications.

Example with **hypothetical** inputs: `V = HKD 50,000,000`, `beta = 1.1`, `F = 20,000`, `M = HKD 50 per index point`:

`N = 1.1 * 50,000,000 / (20,000 * 50) = 55` contracts, approximately **55 short contracts**.

Key residuals: stock-specific and sector risk, basis risk, imperfect beta estimation, index composition, currency, overnight gaps, margin, roll and hedge execution cost.

### Factor risk

Represent portfolio returns approximately as `r_p = beta_market*r_market + sum(beta_j*f_j) + epsilon`. Monitor exposures by country, sector, size, style and currency, alongside gross/net notional and stress losses. Factor neutrality does not eliminate idiosyncratic or liquidity risk.

### Block liquidity

Price a block using reference fair value, size, urgency, expected market impact, unwind horizon, borrow/funding, hedging availability and risk capital. A large block can justify a wider risk premium even when the quoted screen spread is narrow. Discuss how to avoid signaling, how to stage risk transfer, and how to explain the price commercially.

## 6. P&L attribution and risk management

Break down daily P&L by instrument, strategy, time horizon and source:

- Realized execution P&L and spread capture.
- Unrealized mark-to-market inventory P&L.
- Alpha / directional gains and losses.
- Hedge P&L and basis movements.
- Fees, rebates, slippage, financing and borrow.

Reconcile trade-based and position-based accounting; track markouts by fill side and latency. Compare live and simulated fills to detect optimistic backtests.

**Controls:** per-symbol inventory and notional limits, sector/index beta limits, order-size and rate limits, stale-data checks, price collars, volatility/market-state filters, cancel-on-disconnect, heartbeat and kill switch. Define alert, reduce-only and hard-stop actions. Handle overnight and multi-day exposure explicitly.

**When P&L deteriorates:** first verify data and accounting; then segment by venue, symbol, side, signal, inventory, market regime, latency, fill rate and post-fill markout. Test whether signal decay, queue position, fees or hedging slippage changed. Avoid immediately retuning parameters on the same loss window.

## 7. Statistics and time series: interview checklist

- **Expectation/variance/covariance:** derive portfolio variance `w^T Sigma w` and explain correlation versus causality.
- **OLS:** assumptions, residuals, multicollinearity, heteroskedasticity, serial correlation, robust standard errors.
- **Logistic regression:** event probabilities, likelihood, class imbalance and calibration.
- **MLE:** likelihood construction, parameter estimation, confidence intervals.
- **Hypothesis testing:** null/alternative, p-values, effect size, multiple testing, false discovery.
- **Time series:** autocorrelation, stationarity, regime changes, volatility clustering, lead-lag and asynchronous observations.
- **Validation:** walk-forward evaluation, embargo/purging for overlapping labels, independent test sets, selection bias.
- **Sharpe:** mean excess return / standard deviation at a consistent sampling frequency; adjust interpretation for autocorrelation and costs.
- **Drawdown and tail risk:** maximum peak-to-trough loss, expected shortfall, stress scenarios, liquidity-adjusted exposure.
- **Monte Carlo:** simulate uncertain paths and fills, report model sensitivity and confidence intervals.

**Practice problem:** a signal has positive in-sample t-statistics but negative live P&L. Explain leakage, data snooping, regime shifts, execution costs, market impact, delayed signals and wrong fill assumptions.

## 8. Python and automated-strategy architecture

### Research stack

NumPy arrays, pandas for data exploration, scipy/statsmodels for estimation, scikit-learn for simple predictors, profiling and reproducible experiment configuration. For large event streams, compare vectorized and event-driven approaches, measure memory and avoid accidental look-ahead joins.

### Event-driven components

`Market data -> validated book state -> feature engine -> alpha/fair value -> risk-aware quote optimizer -> order manager -> exchange`  
`Fills/positions -> inventory + P&L + hedge engine -> quote optimizer`

**Design questions:** timestamp source and clock alignment, sequence gaps, stale feeds, race between cancels and fills, duplicate events, order acknowledgment state, partial fills, throttles, failover and replay.

### Minimal simulator specification

1. Replay timestamped order-book events and trades.
2. Compute microprice, imbalance and alpha with causal timestamps.
3. Generate bid/ask candidates at valid tick prices.
4. Model queue-ahead, fills, cancellations, partial executions and latency.
5. Update positions, cash and mark-to-market on every event.
6. Apply fees, spread crossings, hedging and risk limits.
7. Produce net P&L, Sharpe, drawdown, turnover, inventory distributions and multi-horizon markouts.
8. Compare baseline mid quoting, inventory skew, alpha skew, and combined models on held-out data.

**Backtest pitfalls:** look-ahead bias, survivorship bias, crossed/stale books, unrealistic fills, free hedging, omitted market impact, and optimizing on the test set.

## 9. Trading judgment and commercial acumen

The objective is not maximum volume or maximum quoted spread in isolation. It is expected **risk-adjusted net P&L** subject to capital, inventory, client service and market constraints.

Be ready to explain:

- When to tighten or widen spreads and when to stop quoting.
- Why you might accept a loss on an individual hedge to reduce total portfolio risk.
- How to balance providing block liquidity with adverse selection and unwind risk.
- How a sub-second alpha differs from a multi-day view in capacity, execution and financing.
- How you would measure whether a model change genuinely improved profitability.

## 10. Interview questions with answer frameworks

1. **How does market making make money?** Spread/flow edge, inventory and directional effects, minus adverse selection, fees and hedging.
2. **Optimal spread?** Optimize expected net value of each quote with fill intensity, risk, alpha and tick constraints.
3. **Adverse selection?** Define side-signed markouts, control for spread and compare conditional outcomes.
4. **Inventory skew?** Long inventory lowers reservation price; explain competing alpha and hedging costs.
5. **Avellaneda–Stoikov?** Derive reservation price and spread under assumptions; critique real-market fit.
6. **Fill probabilities?** Queue-ahead and competing order flow; calibrate with historical order events.
7. **When cross to hedge?** When expected inventory/basis/tail risk reduction outweighs spread and impact costs.
8. **Futures move sharply?** Validate feed, reprice fair value, cancel stale quotes, check basis and risk.
9. **Predict short-term returns?** Causal microstructure features, horizon-specific labels, out-of-sample validation.
10. **OFI?** Net changes in book-side pressure from updates/trades, not just static imbalance.
11. **Signal significance?** Out-of-sample effect, robust inference, multiple-testing controls and net P&L.
12. **Prevent overfitting?** Time splits, simple baselines, purging/embargo, locked holdout and live monitoring.
13. **Correlation vs prediction?** Forward-looking target, causal feature timing, robustness and economic mechanism.
14. **Backtest HFT?** Event replay, queue/latency, fees, realistic fills, gap handling and stress tests.
15. **Hedge Asian equities?** Beta/factor exposure, suitable futures, basis, currency and residual risks.
16. **Manage volatile inventory?** Wider/skewed quotes, size cuts, hedging, hard limits and kill criteria.
17. **Price a block?** Fair value plus expected impact, unwind, funding and risk premium.
18. **Strategy suddenly loses money?** Accounting/data sanity, decomposition, markouts, regime, execution diagnostics.
19. **Design automated Python strategy?** Feature -> model -> quote -> execution -> risk -> monitoring, with replay tests.
20. **Optimize strategy?** Net risk-adjusted objective, capacity and tail constraints, robust out-of-sample evaluation.

## 11. Mock interview case: four questions

**Given:** bid 100.00, ask 100.02, bid size 20,000, ask size 5,000, long 30,000 shares, forecast +0.015 over five seconds.

**Q1: Fair value?** Mid 100.01; forecast-adjusted value 100.025 if alpha is absolute price movement relative to current mid. Microprice 100.016 is another estimate, not additive by default.

**Q2: Quote adjustment?** Lower quote center for inventory, raise it for alpha; compute reservation price from calibrated risk aversion and choose bid/ask via fill economics. Cannot state unique quotes without more parameters.

**Q3: Buy or sell?** Long inventory favors reducing buys and offering more readily; positive alpha may justify holding some exposure. Compare expected gain against inventory and tail risk.

**Q4: Stock falls 0.10; adverse selection?** Examine whether your buys occurred just before the fall and whether their side-signed markouts were negative relative to suitable controls. A market decline alone is not proof of adverse selection; distinguish general inventory loss from conditional toxicity of fills.

## 12. VP-level discussion prompts

- Derive an inventory-optimal reservation price from an exponential-utility objective.
- Explain how tick discreteness changes optimal quoting and queue competition.
- Distinguish forecasting the mid-price from forecasting the conditional return **given a fill**.
- Propose a live A/B test of a new quote-skew signal while controlling market regime and risk.
- Design a hedge policy for correlated stocks across venues with mismatched trading hours.
- Explain why a backtest with strong gross Sharpe may have negative realizable net P&L.
- Present a trading incident: what you observed, how you bounded risk, diagnosed cause and verified the fix.

## 13. Your experience narrative

Structure each relevant project as **Situation -> model/decision -> implementation -> measured result -> risk/lesson**.

Prepare three stories:

1. **ETF market making:** fair value, basket pricing, quoting/hedging, execution risk and measurable outcomes.
2. **Volatility strategy / derivatives:** signal or pricing hypothesis, backtest validation, risk and commercial relevance.
3. **Low-latency execution systems:** how architecture and latency translated into fewer stale quotes, better fills, lower losses or improved strategy capacity.

Use actual metrics only. If you did not own P&L, say precisely what you owned and how you collaborated with traders. Translate engineering contributions into trading outcomes without claiming unsupported profitability.

## 14. Final revision checklist

- [ ] Can derive mid, microprice, OFI, signed markout and reservation price.
- [ ] Can explain Avellaneda–Stoikov assumptions and limitations.
- [ ] Can distinguish alpha, inventory skew, quote width and fill probability.
- [ ] Can design a leak-free, cost-aware event-driven backtest.
- [ ] Can hedge beta with futures and explain residual factor/basis risk.
- [ ] Can attribute trading P&L and investigate adverse selection.
- [ ] Can discuss block pricing, overnight risk and kill-switch policy.
- [ ] Can write and explain a Python research prototype.
- [ ] Can defend three specific project stories with honest metrics.
- [ ] Can answer the 20 questions aloud with a concrete example each.

## Suggested further reading

- Avellaneda, M. and Stoikov, S., *High-Frequency Trading in a Limit Order Book* (2008).
- Cartea, Á., Jaimungal, S. and Penalva, J., *Algorithmic and High-Frequency Trading* (2015).
- Hasbrouck, J., *Empirical Market Microstructure* (2007).
- López de Prado, M., *Advances in Financial Machine Learning* (2018), especially validation caveats.

These references are study suggestions, not a claim that the employer uses any particular model.
