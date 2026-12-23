# Customer Reliability & Order Analytics System

A C++ based e-commerce system designed to manage customer orders, track returns, and analyze customer reliability using Object-Oriented Programming and STL.

## Features

- Customer registration and management.
- Product registration and management.
- Order placement and status tracking.
- Order lifecycle validation.
- Return processing with a configurable return window.
- Return reason and replacement tracking.
- Customer reliability score calculation.
- Tracking of the 10 most recent order outcomes.
- Customer statistics and Top-K / Bottom-K rankings.

## Tech Stack

- **Language:** C++
- **Concepts:** Object-Oriented Programming, STL, Data Structures and Algorithms.
- **Libraries:** Vector, Unordered Map, Algorithm, Chrono.

## Project Structure

| Component | Responsibility |
|---|---|
| Customer | Maintains customer information and order statistics |
| Order | Handles order lifecycle and return validation |
| Product | Stores product information |
| ScoringEngine | Calculates customer reliability scores |
| EcommerceSystem | Coordinates the complete system |

## Compilation and Execution

Requires a C++17 compatible compiler.

```bash
g++ -std=c++17 main.cpp -o main
```

Run the executable:

```bash
./main
```

On Windows:

```powershell
.\main.exe
```

## Future Improvements

- Enhanced customer reliability scoring.
- Persistent storage of customer and order information.
- Advanced customer analytics.
- Improved testing and error handling.
