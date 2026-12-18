import {
  AlertDialog,
  AlertDialogAction,
  AlertDialogContent,
  AlertDialogFooter,
  AlertDialogHeader,
  AlertDialogTitle,
} from "@/components/ui/alert-dialog";
import React from "react";
import { Copy, ShieldAlert } from "lucide-react";
import { Button } from "@/components/ui/button";
import { toast } from "sonner";

export function DeviceActivationCodeDialog(props: {
  open: boolean;
  imei: string;
  activationCode: string;
  onOpenChange: (state: boolean) => void;
  closeDialogCallback: () => void;
}) {
  const [warningAcknowledged, setWarningAcknowledged] = React.useState(false);

  return (
    <AlertDialog open={props.open} onOpenChange={props.onOpenChange}>
      <AlertDialogContent
        onEscapeKeyDown={(e) => {
          if (!warningAcknowledged) {
            e.preventDefault();
          }
        }}
      >
        <AlertDialogHeader>
          <AlertDialogTitle className="w-full text-center">
            Activation code for <span className="font-bold">{props.imei}</span>
          </AlertDialogTitle>
        </AlertDialogHeader>
        {!warningAcknowledged ? (
          <div className="flex w-full flex-col items-center gap-2">
            <ShieldAlert />
            <div className="flex w-full flex-col items-center gap-0 font-bold">
              <p>SECURITY NOTICE</p>
              <p>CREDENTIAL DISCLOSURE</p>
            </div>
            <p className="text-center">
              Please acknowledge the following before viewing the activation
              code:
            </p>
            <p className="text-center">
              The following activation code allows anyone who knows the IMEI
              tied to it, to register as a device. Please make sure you keep it
              safe!
            </p>
          </div>
        ) : (
          <div className="flex w-full flex-col items-center gap-2">
            <div className="relative w-full rounded-md border bg-muted px-4 py-3">
              <code className="block w-full text-center font-mono text-sm break-all">
                {props.activationCode}
              </code>
              <Button
                className="absolute right-1 bottom-1 h-min w-min p-0.5"
                variant="outline"
                onClick={async () => {
                  await window.navigator.clipboard.writeText(
                    props.activationCode
                  );
                  toast.info("Code copied to clipboard", {
                    description:
                      "Try to clear it from your clipboard once you are done.",
                  });
                }}
              >
                <Copy className="h-3! w-3!" />
              </Button>
            </div>
            <p className="text-center">
              You will <span className="font-bold italic">not</span> be able to
              see this activation code again. Make sure to copy it now.
            </p>
          </div>
        )}
        <AlertDialogFooter>
          {!warningAcknowledged ? (
            <Button
              onClick={() => {
                setWarningAcknowledged(true);
              }}
            >
              Acknowledge
            </Button>
          ) : (
            <AlertDialogAction
              onClick={() => {
                setWarningAcknowledged(false);
                props.closeDialogCallback();
              }}
            >
              I have copied the activation code (close)
            </AlertDialogAction>
          )}
        </AlertDialogFooter>
      </AlertDialogContent>
    </AlertDialog>
  );
}
