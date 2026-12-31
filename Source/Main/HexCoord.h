#pragma once

#include "CoreMinimal.h"

// Axial coordinate of a hexagonal tile. Corners point along Y, flat sides face X.
struct FHexCoord
{
    int32 Q = 0;
    int32 R = 0;

    FHexCoord() = default;
    FHexCoord(int32 InQ, int32 InR) : Q(InQ), R(InR) {}

    bool operator==(const FHexCoord& Other) const { return Q == Other.Q && R == Other.R; }
    bool operator!=(const FHexCoord& Other) const { return !(*this == Other); }
    FHexCoord operator+(const FHexCoord& Other) const { return FHexCoord(Q + Other.Q, R + Other.R); }

    // Direction is 0 to 5, counted around the tile
    FHexCoord Neighbour(int32 Direction) const
    {
        static const FHexCoord Offsets[6] = {{1, 0}, {0, 1}, {-1, 1}, {-1, 0}, {0, -1}, {1, -1}};
        return *this + Offsets[Direction];
    }

    // Number of steps between two tiles
    int32 DistanceTo(const FHexCoord& Other) const
    {
        const int32 DQ = Q - Other.Q;
        const int32 DR = R - Other.R;
        return (FMath::Abs(DQ) + FMath::Abs(DR) + FMath::Abs(DQ + DR)) / 2;
    }

    // Center of the tile. CornerRadius is the distance from the center to a corner.
    FVector2D ToPosition(double CornerRadius) const
    {
        return FVector2D(CornerRadius * UE_DOUBLE_SQRT_3 * (Q + R * 0.5), CornerRadius * 1.5 * R);
    }

    // Tile that contains the position
    static FHexCoord FromPosition(const FVector2D& Position, double CornerRadius)
    {
        const double R = Position.Y / (CornerRadius * 1.5);
        const double Q = Position.X / (CornerRadius * UE_DOUBLE_SQRT_3) - R * 0.5;
        const double S = -Q - R;

        // Q + R + S must stay 0, so recalculate the one that was rounded the most
        int32 RoundQ = FMath::RoundToInt32(Q);
        int32 RoundR = FMath::RoundToInt32(R);
        const int32 RoundS = FMath::RoundToInt32(S);
        const double ErrorQ = FMath::Abs(RoundQ - Q);
        const double ErrorR = FMath::Abs(RoundR - R);
        const double ErrorS = FMath::Abs(RoundS - S);
        if (ErrorQ > ErrorR && ErrorQ > ErrorS)
        {
            RoundQ = -RoundR - RoundS;
        }
        else if (ErrorR > ErrorS)
        {
            RoundR = -RoundQ - RoundS;
        }
        return FHexCoord(RoundQ, RoundR);
    }

    friend uint32 GetTypeHash(const FHexCoord& Coord)
    {
        return HashCombine(::GetTypeHash(Coord.Q), ::GetTypeHash(Coord.R));
    }
};
