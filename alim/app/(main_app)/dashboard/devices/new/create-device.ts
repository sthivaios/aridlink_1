"use server";

import prisma from "@/lib/prismacilent";
import { generate_activation_code, get_sha256 } from "@/lib/utils";

export async function createDevice(
  imei: string,
  name: string,
  locationDescription: string,
  CSP_ID?: string
) {
  const activationCode: string = generate_activation_code();

  const prisma_response = await prisma.device.create({
    data: {
      imei: imei,
      name: name,
      locationDescription: locationDescription,
      activationCodeSHA256: get_sha256(activationCode),
      scheduleProfileId: CSP_ID,
    },
  });

  return {
    prisma_return: prisma_response,
    activationCode,
  };
}
