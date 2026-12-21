import { AlimError } from "@/lib/errors/errors";

export class InvalidDeviceActivationCredentials extends AlimError {
  constructor() {
    super(
      "Invalid device activation credentials. No further information can be disclosed.",
      "04-001",
      401
    );
    this.name = "InvalidDeviceRegistrationCredentials";
  }
}
