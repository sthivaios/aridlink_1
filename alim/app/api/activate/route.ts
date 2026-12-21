import { NextResponse } from "next/server";
import { tryCatch } from "@/lib/try-catch";
import {
  alimErrorResponse,
  UnhandledInternalServerException,
} from "@/lib/errors/errors";
import {
  MalformedRequestBody,
  RequestSchemaViolation,
} from "@/lib/errors/misc-errors";
import { z } from "zod";
import { get_sha256, is_valid_luhn } from "@/lib/utils";
import { ActivationCodeReusedAsSecret } from "@/lib/errors/security-violations";
import prisma from "@/lib/prismacilent";
import { InvalidDeviceActivationCredentials } from "@/lib/errors/activation-errors";

function stringifyZodError(error: z.ZodError): string {
  return error.issues
    .map((i) => `${i.path.join(".") || "(root)"}: ${i.message}`)
    .join("; ");
}

const ActivationRequestSchema = z.object({
  imei: z
    .string()
    .regex(/^\d{15}$/, "IMEI must be 15 digits")
    .refine(is_valid_luhn, "Not a valid IMEI"),
  activationCode: z
    .string()
    .regex(/^[0-9a-f]{128}$/i, "Must be a 128 char hexadecimal string"),
  secretKey: z
    .string()
    .regex(/^[0-9a-f]{128}$/i, "Must be a 128 char hexadecimal string"),
});

export async function POST(request: Request) {
  const { data, error } = await tryCatch(request.json());

  if (error) {
    return alimErrorResponse(new MalformedRequestBody());
  }

  const parsedData = ActivationRequestSchema.safeParse(data);
  if (!parsedData.success) {
    return alimErrorResponse(
      new RequestSchemaViolation(stringifyZodError(parsedData.error))
    );
  }

  const { imei, activationCode, secretKey } = parsedData.data;

  if (activationCode === secretKey) {
    return alimErrorResponse(new ActivationCodeReusedAsSecret());
  }

  const { data: fetchedDevice, error: deviceFetchError } = await tryCatch(
    prisma.device.findUnique({
      where: {
        imei: imei,
      },
    })
  );

  if (deviceFetchError || !fetchedDevice) {
    return alimErrorResponse(new InvalidDeviceActivationCredentials());
  }

  if (fetchedDevice?.activationCodeSHA256 != get_sha256(activationCode)) {
    return alimErrorResponse(new InvalidDeviceActivationCredentials());
  }

  const keyHash = get_sha256(secretKey);

  const { data: result, error: activationError } = await tryCatch(
    prisma.device.updateMany({
      where: {
        imei,
        OR: [{ activated: false }, { keySHA256: keyHash }],
      },
      data: { keySHA256: keyHash, activated: true },
    })
  );

  if (activationError) {
    console.error("activation update failed", error);
    return alimErrorResponse(new UnhandledInternalServerException());
  }
  if (result.count === 0) {
    return alimErrorResponse(new InvalidDeviceActivationCredentials());
  }

  return NextResponse.json({ message: "Device activated successfully!" });
}
