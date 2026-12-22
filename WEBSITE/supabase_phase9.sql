-- Phase 9: run once in the Supabase SQL editor (table bin_files of the Firmware Manager).
-- ecu     : 1..3, which STM32 the OTA file is for (old rows: the gateway reads it from the file name)
-- version : already exists (text "x.y.z")
-- hidden  : the admin hides old versions instead of deleting them (the gateway still uses them
--           to rebuild a backup of the running firmware)
alter table bin_files add column if not exists ecu integer check (ecu between 1 and 3);
alter table bin_files add column if not exists hidden boolean not null default false;

-- The admin page updates "hidden" with the publishable key: allow UPDATE of that column if RLS is on.
-- (Skip if your table has RLS disabled. Adapt "authenticated" / "anon" to your login setup.)
-- create policy "admin can hide firmware" on bin_files for update using (true) with check (true);
