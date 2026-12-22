# Deploy your C++ scheduler to one AWS machine

Run each block from the project root in the same macOS terminal. Stop at any failed command. Sections 1 and 2 work without an AWS account. Section 3 uses AWS. **Applying the plan starts billing.** Read section 5 first so you know how to clean up.

The six jobs and the worker in `src/main.cpp` are C++ values. The worker's clock advances in simulated milliseconds. A single Linux process runs the entire simulation and exits. Adding an EC2 instance would give you a second copy of the same simulation. It wouldn't distribute jobs between workers.

| Tool | What you declare | What executes it |
| --- | --- | --- |
| CMake | Sources, includes and C++20 in `CMakeLists.txt` | The compiler builds one executable |
| Docker | Build steps and runtime in `Dockerfile` | Docker runs the executable inside a temporary container |
| Terraform | Desired AWS resources in `infra/terraform/main.tf` | The AWS provider calls AWS APIs from your Mac |
| Ansible | Ordered tasks in `infra/ansible/run.yml` | Your Mac connects over SSH and runs tasks on Ubuntu |

## 1. Establish the expected result

```sh
cmake -S . -B build/native
cmake --build build/native
./build/native/scheduler
```

Jobs 1 and 2 finish at 12 and 15. Job 3 needs two milliseconds, so it would finish at 17 and miss its deadline of 16. Rejection leaves the worker free at 15. Job 4 fits exactly, job 5 has invalid duration, and job 6 finishes at 17. Look for **Accepted assignments: 4**.

Install [Docker Desktop for Apple silicon](https://docs.docker.com/desktop/setup/install/mac-install/) and start it. Wait for the engine to be ready.

```sh
docker version
docker build -t scheduler:lab .
docker run --rm --network none scheduler:lab
```

The dot sends the current directory as the build context. Check `.dockerignore` to see which files are allowed in. The first image stage builds a Linux executable. The second copies that executable and supplies the C++ runtime. The container runs as an unprivileged user. It needs no network once built. The image stays on disk after `--rm` removes the finished container.

**Try this locally.** Change job 3's deadline to 17. Predict which jobs run, rebuild and run again. Job 3 now displaces job 4, so the total stays at four. This shows why the final count is only a smoke test. Restore the deadline to 16 before continuing.

## 2. Check the infrastructure code locally

On this Mac, Homebrew can install the command-line tools. Skip tools already installed.

```sh
brew tap hashicorp/tap
brew install hashicorp/tap/terraform ansible awscli
terraform -chdir=infra/terraform init
terraform -chdir=infra/terraform fmt -check
terraform -chdir=infra/terraform validate
ansible-playbook -i 'localhost,' --syntax-check infra/ansible/run.yml
```

`init` downloads the provider. Keep `.terraform.lock.hcl` in version control when you start using Git. The syntax check does not execute tasks. Never run this Ubuntu playbook against your Mac without the syntax-only flag.

Open `main.tf`. The data blocks look up an existing default VPC, its default subnets and a Canonical Ubuntu image. The resource blocks manage an EC2 key pair, a security group and an instance. References such as `aws_security_group.lab.id` tell Terraform what to create first. The outputs give you the SSH destination and the instance ID.

## 3. Preview and create the AWS lab

Use a sandbox account with permission to read networking and image details and manage the lab EC2 resources. These steps assume IAM Identity Center access. Use your organization's existing AWS profile if available and substitute its name below. [AWS CLI sign-in guide](https://docs.aws.amazon.com/cli/latest/userguide/cli-configure-sso.html)

```sh
aws configure sso --profile scheduler-lab
export AWS_PROFILE=scheduler-lab
export AWS_REGION=ap-southeast-1
export TF_VAR_region="$AWS_REGION"
aws sso login
aws sts get-caller-identity
aws ec2 describe-vpcs --filters Name=is-default,Values=true --query 'Vpcs[].VpcId'
```

Check the account ID and region. An empty list means this region lacks a default VPC. Choose a sandbox region with a [default VPC and public default subnets](https://docs.aws.amazon.com/vpc/latest/userguide/default-vpc.html) and update both region variables. The lab selects the first sorted default subnet and needs outbound internet access for package and image downloads.

Generate a dedicated SSH key once. Use a passphrase. If a key already exists, check it before reuse and avoid overwriting it. Only the public half goes to AWS.

```sh
mkdir -p ~/.ssh
ssh-keygen -t ed25519 -f ~/.ssh/scheduler_lab
ssh-add ~/.ssh/scheduler_lab
export TF_VAR_ssh_ipv4="$(curl -4fsS https://checkip.amazonaws.com)"
echo "$TF_VAR_ssh_ipv4"
terraform -chdir=infra/terraform plan -out=lab.tfplan
```

Confirm the address is your current public IPv4. Terraform appends /32 so only that address can reach TCP port 22. Outbound traffic is unrestricted. Expect three resources to add on the first run. Check the instance type, disk, network and SSH rule before applying. The saved plan already records your choices. **The next command runs without another confirmation.** Budget for [EC2](https://aws.amazon.com/ec2/pricing/on-demand/), [EBS storage](https://aws.amazon.com/ebs/pricing/) and [public IPv4](https://aws.amazon.com/vpc/pricing/). The VM keeps running after the simulation ends.

```sh
terraform -chdir=infra/terraform apply lab.tfplan
HOST="$(terraform -chdir=infra/terraform output -raw host)"
INSTANCE="$(terraform -chdir=infra/terraform output -raw instance_id)"
aws ec2 wait instance-status-ok --instance-ids "$INSTANCE"
```

Terraform records resource IDs in local state under `infra/terraform`. Keep that directory and state until cleanup. Keep plans, state, private keys and credentials out of Git. A new plan compares your configuration to existing resources. If Canonical publishes a newer image, the latest-image lookup can propose replacing the VM. Inspect changes before applying.

## 4. Configure Ubuntu and run the simulation

Get the instance's SSH host fingerprints from the [EC2 system log](https://docs.aws.amazon.com/AWSEC2/latest/UserGuide/connection-prereqs-general.html). If the log is empty, wait for boot and retry.

```sh
aws ec2 get-console-output --instance-id "$INSTANCE" --latest --query Output --output text | grep -A 8 'BEGIN SSH HOST KEY FINGERPRINTS'
ssh -i ~/.ssh/scheduler_lab "ubuntu@$HOST" true
```

Accept the SSH prompt only if its fingerprint matches the corresponding key type in the log. If SSH times out, check your public IP, VPN and subnet route. After an IP change, refresh `TF_VAR_ssh_ipv4`, review a fresh plan and apply it.

```sh
ansible-playbook -i "$HOST," -u ubuntu --private-key ~/.ssh/scheduler_lab infra/ansible/run.yml
```

The trailing comma tells Ansible this is a one-host inventory. Ubuntu's cloud user can use sudo through `become`. Ansible waits for cloud-init, installs Docker, copies the source into a temporary directory, builds the image and removes the directory. Building on EC2 gives you an x86-64 image even though your Mac uses ARM. No image registry account is required.

Look for the scheduling decisions, four accepted assignments and `failed=0`. Run the playbook again after editing C++. The package and service tasks converge on the same state. Temporary staging, building and running are intentional repeated work. To rerun the existing image alone, use

```sh
ssh -i ~/.ssh/scheduler_lab "ubuntu@$HOST" 'sudo docker run --rm --network none scheduler:lab'
```

## 5. Tear down even if deployment failed

Use the same profile, region, Terraform directory and variables. If you opened a new terminal, restore the exports from section 3 and sign in again. Review the destroy list and confirm when prompted.

```sh
terraform -chdir=infra/terraform destroy
terraform -chdir=infra/terraform state list
```

Expect no managed resources left. Check the AWS console for terminated instances and any remaining lab volumes, especially after an interrupted apply. The default network, local SSH key and local Docker image remain. Never delete the state file as a way to tear down AWS resources.
