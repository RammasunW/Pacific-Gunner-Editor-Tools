"""Replace PHSaD's missing-water sentinel with a coastal seabed slope."""
import heapq
import math

WATER = -9999
SHORE_DEPTH = -50.0
DEEP_DEPTH = -400.0
TRANSITION_DISTANCE = 1500.0


def coastal_water_heights(heights, width, height, selection, spacing,
                          transition=TRANSITION_DISTANCE):
    """Depths for water samples, measured from water beside real land.

    Distances are computed on an eight-neighbour grid, including source data
    outside the selection, so the edge of a selection is not a fake coast.
    Land samples, including genuine negative values, are left untouched.
    """
    if width <= 0 or height <= 0 or len(heights) != width * height or spacing <= 0 or transition <= 0:
        raise ValueError('Invalid terrain grid or spacing')
    x0, x1, y0, y1 = selection
    if not (0 <= x0 < x1 <= width and 0 <= y0 < y1 <= height):
        raise ValueError('Invalid selection bounds')
    margin = math.ceil(transition / spacing) + 2
    left, right = max(0, x0-margin), min(width, x1+margin)
    top, bottom = max(0, y0-margin), min(height, y1+margin)
    neighbours = [(dx, dy, spacing * (math.sqrt(2) if dx and dy else 1))
                  for dy in (-1, 0, 1) for dx in (-1, 0, 1) if dx or dy]
    distances = {}
    heap = []
    for y in range(top, bottom):
        for x in range(left, right):
            index = y * width + x
            if heights[index] != WATER:
                continue
            if any(0 <= x+dx < width and 0 <= y+dy < height and
                   heights[(y+dy)*width+x+dx] != WATER for dx, dy, _ in neighbours):
                distances[index] = 0.0
                heapq.heappush(heap, (0.0, index))
    while heap:
        distance, index = heapq.heappop(heap)
        if distance != distances[index]:
            continue
        y, x = divmod(index, width)
        for dx, dy, step in neighbours:
            nx, ny, nd = x+dx, y+dy, distance+step
            if nd >= transition or not (left <= nx < right and top <= ny < bottom):
                continue
            other = ny * width + nx
            if heights[other] == WATER and nd < distances.get(other, transition):
                distances[other] = nd
                heapq.heappush(heap, (nd, other))
    result = {}
    for y in range(y0, y1):
        for x in range(x0, x1):
            index = y*width+x
            if heights[index] == WATER:
                t = min(1.0, distances.get(index, transition)/transition)
                t = t*t*(3.0-2.0*t)
                result[index] = SHORE_DEPTH + (DEEP_DEPTH-SHORE_DEPTH)*t
    return result
