import type { Metadata } from "next";
import "./globals.css";
export const metadata: Metadata = {
  title: "Flight Timer — Make time for your next destination",
  description:
    "Turn deep work into a journey. A flight-inspired focus timer with a living 3D globe.",
};
export default function Layout({ children }: { children: React.ReactNode }) {
  return (
    <html lang="id">
      <body>{children}</body>
    </html>
  );
}
