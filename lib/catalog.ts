export type Airport = {
  iata: string;
  city: string;
  country: string;
  lat: number;
  lon: number;
  timezone: string;
};
export type Route = {
  id: string;
  origin: Airport;
  destination: Airport;
  minutes: number;
  source: string;
  verifiedAt: string;
  basis: string;
};
const airports: Record<string, Airport> = {
  CGK: {
    iata: "CGK",
    city: "Jakarta",
    country: "Indonesia",
    lat: -6.1256,
    lon: 106.655998,
    timezone: "Asia/Jakarta",
  },
  SUB: {
    iata: "SUB",
    city: "Surabaya",
    country: "Indonesia",
    lat: -7.37983,
    lon: 112.787,
    timezone: "Asia/Jakarta",
  },
  DPS: {
    iata: "DPS",
    city: "Denpasar",
    country: "Indonesia",
    lat: -8.748409,
    lon: 115.167123,
    timezone: "Asia/Makassar",
  },
  SIN: {
    iata: "SIN",
    city: "Singapore",
    country: "Singapore",
    lat: 1.35019,
    lon: 103.994,
    timezone: "Asia/Singapore",
  },
  KIX: {
    iata: "KIX",
    city: "Osaka",
    country: "Japan",
    lat: 34.4273,
    lon: 135.244,
    timezone: "Asia/Tokyo",
  },
  NGO: {
    iata: "NGO",
    city: "Nagoya",
    country: "Japan",
    lat: 34.8584,
    lon: 136.805,
    timezone: "Asia/Tokyo",
  },
  FUK: {
    iata: "FUK",
    city: "Fukuoka",
    country: "Japan",
    lat: 33.5859,
    lon: 130.451,
    timezone: "Asia/Tokyo",
  },
};
export const catalog: Route[] = [
  ["CGK", "SUB", 95],
  ["DPS", "SUB", 75],
  ["CGK", "SIN", 105],
  ["SIN", "KIX", 380],
  ["SIN", "NGO", 400],
  ["SIN", "FUK", 360],
].map(([a, b, m]) => ({
  id: `${a}-${b}`,
  origin: airports[a],
  destination: airports[b],
  minutes: Number(m),
  verifiedAt: "2026-12-01",
  basis:
    "Published airline reference; representative duration, not live schedule.",
  source:
    b === "SUB"
      ? "https://www.garuda-indonesia.com/flights/id-id/penerbangan-ke-surabaya"
      : a === "CGK"
        ? "https://www.singaporeair.com/my/en/plan-travel/destinations/flights-from-jakarta-to-singapore/"
        : "https://www.singaporeair.com/sg/en/plan-travel/destinations/flights-from-singapore-to-japan/",
}));
export function distance(r: Route) {
  const rad = (n: number) => (n * Math.PI) / 180;
  const a = r.origin,
    b = r.destination;
  const h =
    Math.sin(rad(b.lat - a.lat) / 2) ** 2 +
    Math.cos(rad(a.lat)) *
      Math.cos(rad(b.lat)) *
      Math.sin(rad(b.lon - a.lon) / 2) ** 2;
  return Math.round(12742 * Math.asin(Math.min(1, Math.sqrt(h))));
}
