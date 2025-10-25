## 1. Theory

### 1.1 Information Partition and Knowledge (Aumann, 1999)

Each agent 1 and 2 has a partition of $\Omega$ denoted by $I_{i}$ as their private information or evidence structure. For example, when $\Omega = \{ w_{1},w_{2},w_{3} \}$, $I_{1}$ might be $\{ \{ w_{1} \},\{ w_{2},w_{3} \} \}$ and $I_{2}$ might be $\{ \{ w_{1},w_{2},w_{3} \} \}$. Abusing the symbol, we define

> **Definition** (information function)
> For agent $i$, the information function $I_{i}(w): \Omega\to\mathcal{P}(\Omega)$ is defined as: 
> $$I_{i}(w) = p,\quad w\in p\in I_{i}$$

Informally, whenever $I_{i}(w) \subseteq p$, we say $i$ knows $p$ at $w$. Thus, we can define the knowledge operator mapping some event $p$ to the event that $i$ knows $p$:

> **Definition** (knowledge operator)
> For agent $i$, the knowledge operator $\text{K}_{i}: \mathcal{P}(\Omega)\to \mathcal{P}(\Omega)$ is defined by 
> $$\text{K}_{i}(p)= \{ w\in \Omega: I_{i}(w)\subseteq p \}$$

> **Definition** (knowledge field)
> For agent $i$, the knowledge field $\mathcal{K}_{i}$ is the arbitrary union and complementation (with respect to $\Omega$) closure of $I_{i}$.

> **Proposition 1** The following are equivalent (TFAE):
> 1. $\text{K}_{i}p = q$
> 2. $q$ is the union of all the events in $I_{i}$ that are included in $p$
> 3. $q$ is the largest element of $\mathcal{K}_{i}$ that is included in $p$

The following are some useful properties of $\text{K}_{i}$:

> **Proposition 2** 
> 1. $\text{K}_{i}[\mathcal{P}(\Omega)] = \{\text{K}_{i}p :p\in \mathcal{P}(\Omega)\} = \mathcal{K}_{i}$
> 2. $\text{K}_{i}p \subseteq p$
> 3. If $p\subseteq q$, then $\text{K}_{i}p \subseteq \text{K}_{i}q$
> 4. $-\text{K}_{i}p \subseteq \text{K}_{i} - \text{K}_{i}p$
> 5. $\text{K}_{i}p = \text{K}_{i}\text{K}_{i}p$
> 6. $\text{K}_{i}(\bigcap_{\alpha}p_{\alpha}) = \bigcap_{\alpha}\text{K}_{i}p_{\alpha}$ for arbitrary index set $\{ \alpha \}$

Now we turn to the interactive knowledge.

> **Definition** (level $n$ common knowledge $\text{K}^n$)
> Recursively define $K^n$ as:
> $$\begin{align}
\text{K}^1p &:= \text{K}_{1}p \cap \text{K}_{2}p \\
\text{K}^{m+1}p  & := \text{K}^1 \text{K}^mp
\end{align}$$

> **Definition** (common knowledge $K^\infty$)
> $$\text{K}^\infty p = \bigcap_{k=1}^\infty \text{K}^kp$$


> **Theorem** (Aumann, 1999, theorem 2.6)
> 
> $\text{K}^\infty p$ is the largest event in $\mathcal{K}_{1}\cap\mathcal{K}_{2}$ that is contained in $p$.

### 1.2 Credence Relation (Eva & Stern, 2023)

Two agents $1$ and $2$ have a common binary relation $\preceq$ over the algebra $\mathcal{P}(\Omega)$ called the at-most-as-confident-as relation (abbr. credence relation) which satisfies the following axioms:

> **Axiom**
> 1. **Transitivity**: $\preceq$ is transitive
> 2. **Non-Triviality**: $\Omega\not\preceq \varnothing$
> 3. **Monotonicity**: For any $p,q\in\mathcal{P}(\Omega)$, if $p\subseteq q$, then $p\preceq q$
> 4. **Disjoint-Union**: If $a\cap c=\varnothing$, $b\cap d=\varnothing$, $a\preceq b$, $c\preceq d$, then $a\cup c\ \preceq\ b\cup d$.

Some useful derived notions:

> **Definition** (equal confidence, strictly less confidence, incomparability)
> The equal-confidence relation $\sim$, strictly-less-confidence relation $\prec$ and the incomparability relation $\mid$ are defined as: 
> 
> $$\begin{align}
p\sim q &\iff p\preceq q\text{ and }q\preceq p \\
p\prec q &\iff p\preceq q \text{ and } q\not\preceq p \\
p\mid q &\iff p\not\preceq q \text{ and } q\not\preceq p
\end{align}$$
>

The following representation of $\preceq$ will also be useful.

> **Definition** (determinant function)
> The determinant function $\Delta: \mathcal{P}(\Omega)\times \mathcal{P}(\Omega)\to \{ 0,1 \}$ is defined as:
> $$\Delta(p,q) = 1 \iff p\preceq q$$
> Then for each agent $i$,
> $$\Delta^w_{i}(p,q):= \Delta(p\wedge I_{i}(w), q\wedge I_{i}(w))$$
> We denote the event $\{ w\in \Omega: \Delta^w_{i}(p,q)= r\}$ by $[\Delta_{i}(p,q)=r]$.

### 1.3 Dilation and Possibility of Agreeing to Disagree

> **Definition** (dilation)
> For some agent $i$, its credence relation dilates upon $p, q$ at the world $w$ iff. $p\not\mid q$ but $(p\wedge I_{i}(w))\mid (q\wedge I_{i}(w))$. Or equivalently, there are some $p,q\in \mathcal{P}(\Omega)$ such that $\Delta(p,q)+\Delta(q,p)\neq0$ but $\Delta^w_{i}(p) + \Delta^w_{i}(q) = 0$.

> **Conjecture 1** 
> There are some admissible $\preceq$ and distinct pair of partitions $I_{1}$, $I_{2}$ and some events $p,q$ such that $\text{K}^\infty[\Delta_{1}(p,q)=1]\cap \text{K}^\infty[\Delta_{2}(p,q)=0]\neq\varnothing$, 

The above claim means that there are some world $w$ such that it is possible for $1$ and $2$ to agree to disagree over $p$ and $q$ even though each agent's opinion of $p$ and $q$ is a common knowledge.

> **Conjecture 2** 
> For all admissible $\preceq$ and distinctive pair of partitions $I_{1}$, $I_{2}$ and events $p,q$, if $\text{K}^\infty[\Delta_{1}(p,q)=1]\cap \text{K}^\infty[\Delta_{2}(p,q)=0]\neq\varnothing$, then for any $w\in\text{K}^\infty[\Delta_{1}(p,q)=1]\cap \text{K}^\infty[\Delta_{2}(p,q)=0]$, for some agent $i\in \{ 1,2 \}$, its credence relation dilates upon $p,q$ at $w$.

The above claim means that dilation is a necessary condition for the possibility of agreeing to disagree.

## 2. Examples in $|\Omega| = 2,3,4$

### 2.1 Goal and Pipeline

Since the complexity of binary relations over $\mathcal{P}(\Omega)$ explodes with $O(2^{2^{2|\Omega|}})$, the goal is, for small sizes of $\Omega$ like $|\Omega| = 2, 3, 4$, to search for examples of $\preceq$, $I_{1}$, $I_{2}$, $p$ and $q$ such that $\text{K}^\infty[\Delta_{1}(p,q)= 1]\cap\text{K}^\infty[\Delta_{2}(p,q)= 0]\neq \emptyset$ and test whether dilation happens.

The pipeline will be:
1. generate all possible $\preceq$ for $\Omega$
	1. generate the base relation $\subseteq$
	2. add one edge to $\subseteq$ and close it under transitivity and disjoint-union
	3. test whether the closed relation has been generated (by hashing)
2. generate all possible partitions $I$ and corresponding knowledge field $\mathcal{K}$ of $\Omega$
	1. compute the Bell number for $|\Omega|$
	2. for small size like $|\Omega|= 2,3,4$ compute and store the outcome of all possible partitions given a fixed representation 
3. for each $\preceq$, each pair of **distinct** partitions $I_{1}$, $I_{2}$ and each $p,q$: 
	1. Compute $[\Delta_{1}(p,q)= 1]$ and $[\Delta_{2}(p,q)= 0]$ and  the common knowledge field $\mathcal{K}_{1} \cap\mathcal{K}_{2}$
	2. Compute $\text{K}^\infty[\Delta_{1}(p,q)= 1]$ and $\text{K}^\infty[\Delta_{2}(p,q)= 0]$  by finding the largest event in $\mathcal{K}_{1} \cap\mathcal{K}_{2}$ that is contained in $\text{K}^\infty[\Delta_{1}(p,q)= 1]$ and $\text{K}^\infty[\Delta_{2}(p,q)= 0]$  respectively
	3. test whether $\text{K}^\infty[\Delta_{1}(p,q)=1]\cap \text{K}^\infty[\Delta_{2}(p,q)=0]\neq\varnothing$
4. if the last test is nonempty
	1. test for each $w$ in the intersection and each agent $i\in \{ 1,2 \}$
		1. whether $\Delta(p,q)+\Delta(q,p)\neq0$ but $\Delta^w_{i}(p) + \Delta^w_{i}(q) = 0$

### 2.2 Numerical Representations

#### Bitstrings

Suppose $\Omega = \{ w_{1},\dots,w_{n} \}$ and denote $|\Omega|$ and $|\mathcal{P}(\Omega)|$ by $n$ and $N$ respectively. Each $p\in \mathcal{P}(\Omega)$ is represented by a bitstring:

$$\ulcorner p \urcorner := (\chi_{p}(w_{1}),\dots,\chi_{p}(w_{n}))$$
This way of coding is of course bijective and we denote the inverse of the coding by $\ulcorner \cdot \urcorner^{-1}$, that is,

$$\ulcorner \ulcorner p \urcorner  \urcorner^{-1} = p$$

Given the bitstring coding, we can oder all $p\in \mathcal{P}(\Omega)$ by $\{ 0, 1, 2,\dots,N -1 \}$:

$$p = p_{k} \iff \sum_{i=1}^n\chi_{p}(w_{i})\cdot 2^{i -1} = k$$

For each binary relation $\preceq$ over the algebra, its determinant function $\Delta$ can be represented by a bitstring function called $\text{row}: \{ 0,1 \}^n\to \{ 0,1 \}^N$:

$$\text{row}[q] = \text{row}(\ulcorner q \urcorner ) = (\Delta(q,p_{0}),\Delta(q,p_{1}),\dots,\Delta(q,p_{N-1}) )$$
For convenience, we denote $\Delta(p,q_{k})$ by $\text{row}[q].\text{bit}(k)$. Note that the count of bits starting from $0$.

#### Commutation and Interpretation of Axioms

Now we show that all set operations between $p,q$ has a corresponding bitstring operation of their codings.

Given the mask bitstring $m = (1,1,\dots,1)$ of length $n$:

1. $p\cap q = \ulcorner \ulcorner p \urcorner \text{ AND } \ulcorner p \urcorner\urcorner^{-1}$ 
2. $p\cup q = \ulcorner \ulcorner p \urcorner \text{ OR } \ulcorner p \urcorner\urcorner^{-1}$
3. $-p$ (relative to $\Omega$) = $\ulcorner \ulcorner m \urcorner \text{ XOR } \ulcorner p \urcorner\urcorner^{-1}$
4. $p\subseteq q \iff \ulcorner p \urcorner \text{ AND } \ulcorner -p \urcorner = \mathbf{0}$ 
5. $p\cap q=\varnothing \iff \ulcorner p \urcorner \text{ AND } \ulcorner p \urcorner = \mathbf{0}$

Then, our axioms of $\preceq$ is interpreted as:

1. **Transitivity**: $\preceq$ is transitive $\iff$
$$\forall pqr, $$


> 1. **Non-Triviality**: $\Omega\not\preceq \varnothing$
> 2. **Monotonicity**: For any $p,q\in\mathcal{P}(\Omega)$, if $p\subseteq q$, then $p\preceq q$
> 3. **Disjoint-Union**: If $a\cap c=\varnothing$, $b\cap d=\varnothing$, $a\preceq b$, $c\preceq d$, then $a\cup c\ \preceq\ b\cup d$.

### 2.3 Algorithms

#### Transitive Closure (Warshall Algorithm)

```pseudo
\begin{algorithm}
\caption{Warshall's Algorithm (Transitive Closure)}
\begin{algorithmic}
  \Procedure{Warshall}{$M, n$}  \Comment{$M$ is an $n \times n$ Boolean matrix}
    \State $T \gets M$
    \For{$k \gets 1$ \To $n$}
      \For{$i \gets 1$ \To $n$}
        \For{$j \gets 1$ \To $n$}
          \State $T[i][j] \gets T[i][j] \lor \big( T[i][k] \land T[k][j] \big)$
        \EndFor
      \EndFor
    \EndFor
    \State \Return $T$
  \EndProcedure
\end{algorithmic}
\end{algorithm}

```

#### Disjoint-Union Closure



#### Field Closure




#### Hashing



## C Jargon

```C
Basic Operations:
  & (AND)     - Both bits must be 1
  | (OR)      - At least one bit must be 1
  ^ (XOR)     - Bits must be different
  ~ (NOT)     - Inverts all bits
  << (LSHIFT) - Shifts bits left (multiply by 2^n)
  >> (RSHIFT) - Shifts bits right (divide by 2^n)

Common Patterns:
  Set bit n:     num |= (1u << n)
  Clear bit n:   num &= ~(1u << n)
  Toggle bit n:  num ^= (1u << n)
  Check bit n:   (num >> n) & 1u
  Power of 2:    num && !(num & (num-1u))
  Count bits:    while(num) { num &= num-1u; count++; }
```


## Question

- [ ] "“IÖoÜ is the set of all those states that i cannot distinguish from o.” (Aumann, 1999, p. 267) ???  
But if the Omega is generated by a propositional language, then every w can be distinguished by the agent.  
  
How to motivate the information or evidence structure?  
The accessibility relation; the function kappa as Aumann suggests; or start from the syntax and argue the evidence or information must come as partitional (i am doubtful about this approach)"