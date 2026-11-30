# Theoretical Motivation

A digital controller is designed for a fixed sample period $T$. Both the discretisation of the plant and the controller coefficients depend on $T$, so the design is only valid as long as the controller is executed exactly every $T$. Jitter violates exactly this assumption.

## Discretisation with a fixed period

For a continuous plant $\dot x = A x + B u$ with zero-order hold, the discrete model is

$$
x_{k+1} = \Phi(T)\,x_k + \Gamma(T)\,u_k,
\qquad
\Phi(T) = e^{AT},
\qquad
\Gamma(T) = \int_0^{T} e^{A\tau}\,\mathrm{d}\tau\,B .
$$

A pole $s_i$ of the continuous system maps to $z_i = e^{s_i T}$. The stable left half-plane maps to the inside of the unit circle; the closed loop is stable if all poles of $\Phi(T) - \Gamma(T)K$ lie inside $|z| < 1$.

## Effect of jitter on the poles

If the controller runs with the actual period $T_k = T + J_k$ instead of $T$, the plant evolves with $\Phi(T_k)$ and $\Gamma(T_k)$, while the controller gain $K$ was designed for $T$. The closed-loop poles move with every cycle.

Example: integrator plant $\dot x = b\,u$ with a proportional controller $u_k = -K x_k$:

$$
x_{k+1} = (1 - bK\,T_k)\,x_k ,
\qquad
z(T_k) = 1 - bK\,T_k .
$$

The design places the pole at $z_0 = 1 - bKT$. With jitter the pole moves along the real axis:

$$
z(T_k) = 1 - (1 - z_0)\,\frac{T_k}{T} ,
\qquad
|z(T_k)| < 1 \iff T_k < \frac{2}{1 - z_0}\,T .
$$

| Design pole $z_0$ | Maximum tolerable period $T_k$ | Maximum jitter |
|---|---|---|
| 0.8 (slow) | $10\,T$ | $+900\,\%$ |
| 0 (deadbeat) | $2\,T$ | $+100\,\%$ |
| −0.8 (aggressive) | $1.11\,T$ | $+11\,\%$ |

The faster the controller is designed, the closer its poles lie to the unit circle in the direction of the jitter, and the less timing deviation it tolerates before a pole leaves the unit circle and the loop becomes unstable.

## Delay and the root locus

Late execution within the period (input-output latency $\tau$) acts as a dead time $e^{-s\tau}$. It reduces the phase margin by $\omega_c \tau$ at the crossover frequency $\omega_c$. In the $z$-domain a delay of one sample adds a pole at $z = 0$; the root-locus branches bend towards the unit circle and cross it at a lower gain than without the delay.

```{note}
With a time-varying period, the frozen poles $z(T_k)$ of every single cycle inside the unit circle are not sufficient for stability of the switched system. The criterion only illustrates the mechanism; a rigorous bound needs e.g. the joint spectral radius or a common Lyapunov function.
```

```{todo}
Add a root-locus plot of a representative VCU controller with nominal and jittered sample period, and derive the jitter requirement (R2 in the requirement analysis) from it.
```
