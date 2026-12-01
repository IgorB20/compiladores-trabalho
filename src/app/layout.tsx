import type { Metadata } from "next";
import "./globals.css";
export const metadata: Metadata = { title: "Compiler IDE — your language, your workspace", description: "A focused workspace for your custom language and C++ compiler." };
export default function RootLayout({ children }: Readonly<{ children: React.ReactNode }>) { return <html lang="en"><body>{children}</body></html>; }
